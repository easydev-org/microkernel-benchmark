/* shims/linux/mkb_entry_linux.c — Linux entry wrapper: main() -> mkb_main().
 * Kept separate so bench bodies never contain an OS-specific entry symbol. */
int mkb_main(void);
int main(void) { return mkb_main(); }
