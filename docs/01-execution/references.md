# References

The four lessons are enough for a first pass through Chapter 1. Use these references when you want more detail about something you observed.

| Question | Reference |
| --- | --- |
| What do GCC's build options do? | [GCC Overall Options](https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html) |
| How do I inspect symbols and instructions? | [GNU binutils manual](https://sourceware.org/binutils/docs/binutils.html), covering `nm`, `objdump`, and `readelf` |
| What does the linker do? | [GNU ld manual](https://sourceware.org/binutils/docs/ld.html) |
| Where do function arguments and results go? | [System V AMD64 ABI](https://gitlab.com/x86-psABIs/x86-64-ABI) |
| How does Linux launch an executable? | [execve manual](https://man7.org/linux/man-pages/man2/execve.2.html) |
| How are shared libraries loaded? | [Dynamic linker manual](https://man7.org/linux/man-pages/man8/ld.so.8.html) |

## About the Platform

The walkthrough uses Linux x86-64, GCC, GNU binutils, and the System V AMD64 calling convention. The commands and register examples refer to that environment. Compiler versions and defaults can change the output without changing the result.

On macOS, Clang can compile the C source, but the binary format and inspection tools differ; start with `nm`, `otool`, and LLDB. On Windows, MSVC and `dumpbin` provide corresponding build and inspection tools, with a different calling convention. Follow the Linux walkthrough first if you want output comparable to the lessons.
