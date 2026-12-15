#ifndef COMMON_H
#define COMMON_H

/* Shared simulator types and constants. */

#include <stdint.h>

#ifndef OSCFG_H
#include "os-cfg.h"
#endif

#ifndef OSMM_H
#include "os-mm.h"
#endif

#define ADDRESS_SIZE	20
#define OFFSET_LEN	10
#define FIRST_LV_LEN	5
#define SECOND_LV_LEN	5
#define SEGMENT_LEN     FIRST_LV_LEN
#define PAGE_LEN        SECOND_LV_LEN

#define NUM_PAGES	(1 << (ADDRESS_SIZE - OFFSET_LEN))
#define PAGE_SIZE	(1 << OFFSET_LEN)

enum ins_opcode_t {
	CALC,	// Consume one CPU time slot
	ALLOC,	// Allocate memory
#ifdef MM_PAGING
	MALLOC, // Allocate dynamic memory
#endif
	FREE,	// Release a memory block
	READ,	// Read one byte from memory
	WRITE	// Write one byte to memory
};

/* An instruction has up to three operands. */
struct inst_t {
	enum ins_opcode_t opcode;
	uint32_t arg_0;
	uint32_t arg_1;
	uint32_t arg_2;
};

struct code_seg_t {
	struct inst_t * text;
	uint32_t size;
};

struct trans_table_t {
	/* A row in the page table of the second layer */
	struct  {
		addr_t v_index; // Virtual page index
		addr_t p_index; // Physical page index
	} table[1 << SECOND_LV_LEN];
	int size;
};

/* Map virtual addresses to physical addresses. */
struct page_table_t {
	/* Translation table for the first layer */
	struct {
		addr_t v_index;	// Virtual index
		struct trans_table_t * next_lv;
	} table[1 << FIRST_LV_LEN];
	int size;	// Number of first-level entries
};

/* Process control block (PCB) */
struct pcb_t {
	uint32_t pid;	// PID
	uint32_t priority; // Default priority from the process file
	struct code_seg_t * code;	// Code segment
	addr_t regs[10]; // Registers used by the legacy memory instructions
	uint32_t pc; // Index of the next instruction
#ifdef MLQ_SCHED
	// MLQ selects the queue using the priority from the simulation configuration.
	uint32_t prio;     
#endif
#ifdef MM_PAGING
	struct mm_struct *mm;
	struct memphy_struct *mram;
	struct memphy_struct **mswp;
	struct memphy_struct *active_mswp;
#ifdef MM_PAGING_HEAP_GODOWN
	uint32_t vmemsz;
#endif
#endif
	struct page_table_t * page_table; // Page table
	uint32_t bp;	// Break pointer

};

#endif

