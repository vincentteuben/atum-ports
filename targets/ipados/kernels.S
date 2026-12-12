// Documentation of the exact little-endian A64 fixtures in *_image.h.
// Not linked into the app; the stored bytes are interpreted.
.text
.globl _hello
_hello:
    mov w0, #42
    ret
.globl _context
_context:
    ldr w8, [x0]
    add w8, w8, #1
    str w8, [x0]
    add w0, w8, #0
    ret
