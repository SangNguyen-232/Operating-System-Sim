/* Virtual memory management for the paging simulator. */

#include "string.h"
#include "mm.h"
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

static pthread_mutex_t mmvm_lock = PTHREAD_MUTEX_INITIALIZER;

/* Append a copy of the region to the free list for the data area. */
int enlist_vm_freerg_list(struct mm_struct *mm, struct vm_rg_struct rg_elmt)
{
    // The end address is exclusive, so equal bounds describe an empty region.
    if (rg_elmt.rg_start >= rg_elmt.rg_end )
        return -1;

    // The list owns its copy and must not inherit the original next pointer.
    struct vm_rg_struct *new_node = (struct vm_rg_struct *)malloc(sizeof(struct vm_rg_struct));
    if (!new_node)
        return -1;

    *new_node = rg_elmt;
    new_node->rg_next = NULL;

    struct vm_rg_struct *current = mm->mmap->vm_freerg_list;

    if (current == NULL) {
        mm->mmap->vm_freerg_list = new_node;
    } else {
        // Keep existing regions ahead of the new region in the first-fit search.
        while (current->rg_next != NULL) current = current->rg_next;
        current->rg_next = new_node;
    }
    printf("Free regions after insertion:\n");
    current = mm->mmap->vm_freerg_list;
    while (current != NULL) {
      if (current->rg_start==0 && current->rg_end==0) current=current->rg_next;
        printf("[%lu %lu] -> ", current->rg_start, current->rg_end);
        current = current->rg_next;
    }
    printf("NULL\n");
    return 0;
}

/* Look up a virtual memory area by its position in the list. */
struct vm_area_struct *get_vma_by_num(struct mm_struct *mm, int vmaid)
{
  struct vm_area_struct *pvma= mm->mmap;

  if(mm->mmap == NULL)
    return NULL;

  int vmait = 0;
  
  while (vmait < vmaid)
  {
    if(pvma == NULL)
	  return NULL;

    vmait++;
    pvma = pvma->vm_next;
  }

  return pvma;
}

/* A region ID indexes the process's symbol table. */
struct vm_rg_struct *get_symrg_byid(struct mm_struct *mm, int rgid)
{
  if(rgid < 0 || rgid >= PAGING_MAX_SYMTBL_SZ)
    return NULL;

  return &mm->symrgtbl[rgid];
}

/* Reuse a free region or extend the data area in whole pages. */
int __alloc(struct pcb_t *caller, int vmaid, int rgid, int size, int *alloc_addr)
{
    pthread_mutex_lock(&mmvm_lock);

  struct vm_rg_struct rgnode = {0};

  /* Both allocation instructions currently search area 0. */
  if (get_free_vmrg_area(caller, 0, size, &rgnode) == 0)
  {
    caller->mm->symrgtbl[rgid].rg_start = rgnode.rg_start;
    caller->mm->symrgtbl[rgid].rg_end = rgnode.rg_end;

    caller->mm->symrgtbl[rgid].vmaid = rgnode.vmaid;
    printf("Allocated region %d [%lu, %lu)\n", rgid,
           caller->mm->symrgtbl[rgid].rg_start, caller->mm->symrgtbl[rgid].rg_end);
    *alloc_addr = rgnode.rg_start;
 pthread_mutex_unlock(&mmvm_lock);
    return 0;
  }

  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, 0);
  int inc_sz = PAGING_PAGE_ALIGNSZ(size);
  int old_sbrk;

  old_sbrk = cur_vma->sbrk;

  int a;
  inc_vma_limit(caller, vmaid, inc_sz,&a);

  /* The region covers only the requested bytes. Return any padding to the free list. */
  caller->mm->symrgtbl[rgid].rg_start = old_sbrk;
  caller->mm->symrgtbl[rgid].rg_end = old_sbrk + size;
  printf("Allocated region %d [%lu, %lu)\n", rgid,
         caller->mm->symrgtbl[rgid].rg_start, caller->mm->symrgtbl[rgid].rg_end);
  *alloc_addr = old_sbrk;

  struct vm_area_struct *remain_rg = get_vma_by_num(caller->mm, 0);
  if (old_sbrk + size < remain_rg->sbrk)
  {
    struct vm_rg_struct *rg_free = calloc(1, sizeof(struct vm_rg_struct));
    rg_free->rg_start = old_sbrk + size;
    rg_free->rg_end = remain_rg->sbrk;
    enlist_vm_freerg_list(caller->mm, *rg_free);
  }

  pthread_mutex_unlock(&mmvm_lock);
  return 0;
}

/* Clear the symbol table entry and return the region to the free list. */
int __free(struct pcb_t *caller, int rgid)
{
  pthread_mutex_lock(&mmvm_lock);

  if (rgid < 0 || rgid >= PAGING_MAX_SYMTBL_SZ)
  {
    pthread_mutex_unlock(&mmvm_lock);
    return -1;
  }

  struct vm_rg_struct *rgnode = get_symrg_byid(caller->mm, rgid);

  if (rgnode->rg_start == 0 && rgnode->rg_end == 0)
  {
    pthread_mutex_unlock(&mmvm_lock);
    return -1;
  }
  struct vm_rg_struct *freerg_node = calloc(1, sizeof(struct vm_rg_struct));
  freerg_node->rg_start = rgnode->rg_start;
  freerg_node->rg_end = rgnode->rg_end;
  freerg_node->rg_next = NULL;

  rgnode->rg_start = rgnode->rg_end = 0;
  rgnode->rg_next = NULL;

  enlist_vm_freerg_list(caller->mm, *freerg_node);

  pthread_mutex_unlock(&mmvm_lock);
  return 0;
}

/* The alloc instruction requests space in the data area. */
int pgalloc(struct pcb_t *proc, uint32_t size, uint32_t reg_index)
{
  int addr;

  return __alloc(proc, 0, reg_index, size, &addr);
}

/* The malloc instruction requests the heap, but the allocator still uses area 0. */
int pgmalloc(struct pcb_t *proc, uint32_t size, uint32_t reg_index)
{
  int addr;

  return __alloc(proc, 1, reg_index, size, &addr);
}

/* The free instruction identifies a region by its symbol table index. */
int pgfree_data(struct pcb_t *proc, uint32_t reg_index)
{
   return __free(proc, reg_index);
}

/* Resolve a virtual page number to a physical frame number. */
int pg_getpage(struct mm_struct *mm, int pgn, int *fpn, struct pcb_t *caller)
{
  uint32_t pte = mm->pgd[pgn];
 
  if (!PAGING_PTE_PAGE_PRESENT(pte))
  { /* A page fault requires a RAM frame for the requested page. */
    int vicpgn, swpfpn; 
    int vicfpn;
    uint32_t vicpte;

     int tgtfpn = PAGING_PTE_SWP(pte); // Swap frame holding the requested page

    /* Reserve a swap frame for the victim before reusing its RAM frame. */
    if(find_victim_page(caller->mm, &vicpgn) == -1) return -1;
    if(MEMPHY_get_freefp(caller->active_mswp, &swpfpn) == -1) return -1;

    vicpte = mm->pgd[vicpgn];
    vicfpn = PAGING_FPN(vicpte);

    /* Save the victim before loading the requested page into the same frame. */
    __swap_cp_page(caller->mram, vicfpn, caller->active_mswp, swpfpn);
    __swap_cp_page(caller->active_mswp, tgtfpn, caller->mram, vicfpn);

    /* Update page table */
    pte_set_swap(&mm->pgd[vicpgn], 0, swpfpn);

    pte_set_fpn(&mm->pgd[pgn], vicfpn);
    // TODO Verify why the local entry uses the swap frame instead of the RAM frame.
    pte_set_fpn(&pte, tgtfpn);

    enlist_pgn_node(&caller->mm->fifo_pgn,pgn);
  }

  *fpn = PAGING_PTE_FPN(pte);

  return 0;
}

/* Read one byte at a virtual address. */
int pg_getval(struct mm_struct *mm, int addr, BYTE *data, struct pcb_t *caller)
{
  int pgn = PAGING_PGN(addr);
  int off = PAGING_OFFST(addr);
  int fpn;

  /* Resolve the page before adding the byte offset. */
  if(pg_getpage(mm, pgn, &fpn, caller) != 0) 
    return -1; /* invalid page access */

  int phyaddr = (fpn << PAGING_ADDR_FPN_LOBIT) + off;

  MEMPHY_read(caller->mram,phyaddr, data);

  return 0;
}

/* Write one byte at a virtual address. */
int pg_setval(struct mm_struct *mm, int addr, BYTE value, struct pcb_t *caller)
{
  int pgn = PAGING_PGN(addr);
  int off = PAGING_OFFST(addr);
  int fpn;

  /* Resolve the page before adding the byte offset. */
  if(pg_getpage(mm, pgn, &fpn, caller) != 0) 
    return -1; /* invalid page access */

  int phyaddr = (fpn << PAGING_ADDR_FPN_LOBIT) + off;

  MEMPHY_write(caller->mram,phyaddr, value);

   return 0;
}

/* Keep the region locked from the bounds check through the read. */
int __read(struct pcb_t *caller, int rgid, int offset, BYTE *data)
{
  pthread_mutex_lock(&mmvm_lock);
  struct vm_rg_struct *currg = get_symrg_byid(caller->mm, rgid);
  if (!currg || offset < 0 || currg->rg_start + offset >= currg->rg_end) {
    fprintf(stderr, "PID %u: invalid read at region %d, offset %d\n",
            caller->pid, rgid, offset);
    pthread_mutex_unlock(&mmvm_lock);
    return -1;
  }
  int result = pg_getval(caller->mm, currg->rg_start + offset, data, caller);
  pthread_mutex_unlock(&mmvm_lock);
  return result;
}

/* The read instruction currently assigns the byte only to a local copy of destination. */
int pgread(
		struct pcb_t * proc, // Process executing the instruction
		uint32_t source, // Source region ID
		uint32_t offset, // Byte offset within the region
		uint32_t destination) 
{
  BYTE data;
  int val = __read(proc, source, offset, &data);

  if (val != 0) return val;
  destination = (uint32_t) data;
#ifdef IODUMP
  printf("read region=%d offset=%d value=%d\n", source, offset, data);
#ifdef PAGETBL_DUMP
  print_pgtbl(proc, 0, -1); // Dump the page table up to the end of the data area.
#endif
  MEMPHY_dump(proc->mram);
#endif

  return val;
}

/* Keep the region locked from the bounds check through the write. */
int __write(struct pcb_t *caller, int rgid, int offset, BYTE value)
{
  pthread_mutex_lock(&mmvm_lock);
  struct vm_rg_struct *currg = get_symrg_byid(caller->mm, rgid);
  if (!currg || offset < 0 || currg->rg_start + offset >= currg->rg_end) {
    fprintf(stderr, "PID %u: invalid write at region %d, offset %d\n",
            caller->pid, rgid, offset);
    pthread_mutex_unlock(&mmvm_lock);
    return -1;
  }
  int result = pg_setval(caller->mm, currg->rg_start + offset, value, caller);
  pthread_mutex_unlock(&mmvm_lock);
  return result;
}

/* The trace records the attempted write before the bounds check. */
int pgwrite(
		struct pcb_t * proc, // Process executing the instruction
		BYTE data, // Byte to write
		uint32_t destination, // Destination region ID
		uint32_t offset)
{
#ifdef IODUMP
  printf("write region=%d offset=%d value=%d\n", destination, offset, data);
#ifdef PAGETBL_DUMP
  print_pgtbl(proc, 0, -1); // Dump the page table up to the end of the data area.
#endif
  MEMPHY_dump(proc->mram);
#endif

  return __write(proc, destination, offset, data);
}


/* Walk the process page table to reclaim frames. */
int free_pcb_memph(struct pcb_t *caller)
{
  int pagenum, fpn;
  uint32_t pte;


  for(pagenum = 0; pagenum < PAGING_MAX_PGN; pagenum++)
  {
    pte= caller->mm->pgd[pagenum];

    if (!PAGING_PTE_PAGE_PRESENT(pte))
    {
      fpn = PAGING_PTE_FPN(pte);
      MEMPHY_put_freefp(caller->mram, fpn);
    } else {
      fpn = PAGING_PTE_SWP(pte);
      MEMPHY_put_freefp(caller->active_mswp, fpn);    
    }
  }

  return 0;
}

/* Describe a proposed region starting at the current data break. */
struct vm_rg_struct* get_vm_area_node_at_brk(struct pcb_t *caller, int vmaid, int size, int alignedsz)
{
  struct vm_rg_struct * newrg;
  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, 0);

  newrg = calloc(1, sizeof(struct vm_rg_struct));
newrg->rg_start = cur_vma->sbrk;
  newrg->rg_end = newrg->rg_start + size;

  return newrg;
}

/* Check the proposed range against other regions in the data area. */
int validate_overlap_vm_area(struct pcb_t *caller, int vmaid, int vmastart, int vmaend)
{
  vmaid=0;
   struct mm_struct *mm = caller->mm;

    for (int i = 0; i < PAGING_MAX_SYMTBL_SZ; i++) {
        struct vm_rg_struct *rg = &mm->symrgtbl[i];

        // Skip unallocated regions
        if (rg->rg_start == -1 || rg->rg_end == -1) {
            continue;
        }

        // Skip regions with a different vmaid
        if (rg->vmaid != vmaid) {
            continue;
        }

      

        // Skip the region being validated
        if (rg->rg_start == vmastart && rg->rg_end == vmaend) {
          
            continue;
        }

      

        if (OVERLAP(rg->rg_start, rg->rg_end, vmastart, vmaend)) {
          
            return -1; // Overlap detected
        }
    }

   printf("  No overlap detected\n");
    return 0;
}

/* Extend the data area and request RAM frames for the new pages. */
int inc_vma_limit(struct pcb_t *caller, int vmaid, int inc_sz, int* inc_limit_ret)
{
  vmaid=0;
  struct vm_rg_struct * newrg = calloc(1, sizeof(struct vm_rg_struct));
  int inc_amt = PAGING_PAGE_ALIGNSZ(inc_sz);
  int incnumpage =  inc_amt / PAGING_PAGESZ;
  struct vm_rg_struct *area = get_vm_area_node_at_brk(caller, 0, inc_sz, inc_amt);
  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, 0);

  int old_end = cur_vma->vm_end;

  if (validate_overlap_vm_area(caller, vmaid, area->rg_start, area->rg_end) < 0)
    return -1;

  cur_vma->vm_end += inc_sz;
  cur_vma->sbrk += inc_sz;

  if (vm_map_ram(caller, area->rg_start, area->rg_end, 
                    old_end, incnumpage , newrg) < 0)
    return -1;

  return 0;

}

/* New pages enter at the head, so the tail holds the oldest page. */
int find_victim_page(struct mm_struct *mm, int *retpgn) 
{
   struct pgn_t *pg = mm->fifo_pgn;

  if (!pg)
  {
    return -1;
  }
  struct pgn_t *prev = NULL;
  while (pg->pg_next)
  {
    prev = pg;
    pg = pg->pg_next;
  }
  *retpgn = pg->pgn;
  if (prev) prev->pg_next = NULL;
  else mm->fifo_pgn = NULL;

  free(pg);

  return 0;
}

/* Take the first free region large enough for the requested number of bytes. */
int get_free_vmrg_area(struct pcb_t *caller, int vmaid, int size, struct vm_rg_struct *newrg)
{
  vmaid=0;
  struct vm_area_struct *cur_vma = get_vma_by_num(caller->mm, 0);

  struct vm_rg_struct *rgit = cur_vma->vm_freerg_list;

  if (rgit == NULL)
    return -1;
if (rgit->rg_start==rgit->rg_end) {
  if(rgit->rg_next!=NULL) {
    rgit=rgit->rg_next;
  }
}
  /* Leave a sentinel if the search finds no suitable region. */
  newrg->rg_start = newrg->rg_end = -1;

  while (rgit != NULL && rgit->vmaid == vmaid)
  {
    if (rgit->rg_start + size <= rgit->rg_end)
    { /* Current region has enough space */
      newrg->rg_start = rgit->rg_start;
      newrg->rg_end = rgit->rg_start + size;

      /* Keep any unused suffix on the free list. */
      if (rgit->rg_start + size < rgit->rg_end)
      {
        rgit->rg_start = rgit->rg_start + size;
      }
      else
      { /* For an exact fit, replace this node with its successor if possible. */
        struct vm_rg_struct *nextrg = rgit->rg_next;

        if (nextrg != NULL)
        {
          rgit->rg_start = nextrg->rg_start;
          rgit->rg_end = nextrg->rg_end;

          rgit->rg_next = nextrg->rg_next;

          free(nextrg);
        }
        else
        { /* Keep an empty node at the end of the list. */
          rgit->rg_start = rgit->rg_end;
          rgit->rg_next = NULL;
        }
      }
      return 0;
    }
    else
    {
      rgit = rgit->rg_next;
    }
  }

 if(newrg->rg_start == -1) // new region not found
   return -1;

 return 0;
}
