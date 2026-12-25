/* 32-bit binder protocol v7, as used by the box's Android 4.x libbinder. */
#include <stdint.h>
#include <sys/ioctl.h>
struct bwr { int32_t write_size, write_consumed; uint32_t write_buffer;
             int32_t read_size, read_consumed; uint32_t read_buffer; };
struct btd { uint32_t handle, cookie, code, flags; int32_t pid, uid;
             uint32_t data_size, offsets_size, data, offsets; };
#define BC_TRANSACTION          _IOW('c', 0, struct btd)
#define BC_REPLY                _IOW('c', 1, struct btd)
#define BC_FREE_BUFFER          _IOW('c', 3, int)
#define BR_TRANSACTION          _IOR('r', 2, struct btd)
#define BR_REPLY                _IOR('r', 3, struct btd)
#define BR_TRANSACTION_COMPLETE _IO('r', 6)
