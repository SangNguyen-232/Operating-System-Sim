# L05_2212912 — Bản gộp mẫu MLQ và phân trang

Bản này dùng mã nguồn và dữ liệu của BTL(MM). Mã lập lịch trong src/sched.c và hàng đợi trong src/queue.c giống hệt BTL(Sched). Không cần sao chép các tệp .o hay chương trình os cũ.

## Biên dịch và chạy

Mở terminal MSYS2 UCRT64 hoặc Linux có GCC, GNU Make và pthread. Đứng trong thư mục chứa Makefile và chạy

~~~sh
make -B os
./os os_1_singleCPU_mlq_paging
./os os_1_mlq_paging
~~~

Chỉ truyền tên tệp. Chương trình tự thêm input/ vào trước tên. Mỗi cấu hình trên có 8 tiến trình. Tìm 8 dòng “has finished” và lần lượt 1 hoặc 4 dòng “stopped”. Thứ tự log có thể thay đổi giữa các lần chạy.

Để thử riêng bộ lập lịch sau khi biên dịch os, chạy

~~~sh
gcc -iquote include -Wall tests/check_mlq.c obj/sched.o obj/queue.o -lpthread -o check_mlq
./check_mlq
~~~

Bài thử thêm các tiến trình có mức 139 và 138, kiểm tra thứ tự FIFO ở mức 138 và tỉ lệ 2 lượt cho mức 138 trên 1 lượt cho mức 139.

## Các điểm cần gộp

- Trong include/os-cfg.h, bật MLQ_SCHED trước khi common.h khai báo struct pcb_t. Giữ MAX_PRIO bằng 140, MM_PAGING và MM_PAGING_HEAP_GODOWN.
- Trong include/sched.h, dùng OS_SIM_SCHED_H để tránh trùng QUEUE_H bên include/queue.h. Makefile dùng -iquote include để thư viện pthread vẫn tìm được <sched.h> của hệ thống.
- Trong src/os.c, giữ phần đọc RAM, bốn vùng swap và kích thước bộ nhớ ảo của BTL(MM). Lấy phép gán proc->prio từ BTL(Sched). Trường priority là giá trị mặc định trong tệp tiến trình. MLQ dùng trường prio lấy từ cấu hình.
- Bản mẫu cũng bổ sung các header còn thiếu, sửa cảnh báo biên dịch, khởi tạo dữ liệu bộ nhớ, kết thúc nhánh MALLOC trong loader, kiểm tra cấu hình và trả khóa khi truy cập bộ nhớ lỗi. CPU đang rảnh có thể dừng sau khi loader hoàn tất.

## Dữ liệu kiểm thử

Các tệp input/ được giữ nguyên. Mỗi cấu hình MLQ có phân trang gồm ba phần.

1. Dòng đầu ghi độ dài lát thời gian, số CPU và số tiến trình.
2. Dòng tiếp theo ghi dung lượng RAM, bốn vùng swap và kích thước bộ nhớ ảo.
3. Mỗi tiến trình có thời điểm bắt đầu, tên tệp trong input/proc/ và mức ưu tiên từ 0 đến 139.

Sáu cấu hình đã được chạy thử là test, test1, os_1_singleCPU_mlq_paging, os_1_mlq_paging, os_1_mlq_paging_small_1K và os_1_mlq_paging_small_4K. Việc chạy hết tiến trình chưa xác nhận mọi thuật toán quản lý bộ nhớ đều chính xác.

- m0s ghi vào offset 1000 trong vùng chỉ có 100 byte. p0s và p5s đọc và ghi vùng 2, 3 khi chưa cấp phát. Chương trình báo các truy cập này trên stderr và tiếp tục mô phỏng.
- sched, sched_0, sched_1 và os_1_singleCPU_mlq dùng định dạng cũ thiếu dòng bộ nhớ. os_0_mlq_paging khai báo 4 tiến trình nhưng chỉ có 2 dòng. Bản mẫu báo lỗi cho các cấu hình này.
