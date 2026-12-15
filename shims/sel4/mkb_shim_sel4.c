/* shims/sel4/mkb_shim_sel4.c — seL4 target (STUB).
 *
 * Implement bench/mkb_shim.h using seL4 primitives:
 *   ipc_roundtrip -> seL4_Call(req_cap, &msg) / server seL4_ReplyRecv
 *   yield         -> seL4_Yield()
 *   mem_copy      -> memcpy (libsel4)
 *   result        -> seL4_DebugPutChar-based printf (or a shared ring the harness reads)
 *
 * Building needs the seL4 toolchain (aarch64 or x86_64) and a capDL/roottask
 * harness that wires two threads with an endpoint cap (req) + reply. Drop the
 * implementation here; the bench bodies are unchanged. See docs/design.md.
 */
#error "seL4 shim not implemented yet — fill in mkb_shim_sel4.c (see docs/design.md)"
