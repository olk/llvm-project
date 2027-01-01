<!-- If you want to modify sections/contents permanently, you should modify both
ReleaseNotes.md and ReleaseNotesTemplate.txt. -->

(lld-release-release-notes)=

# lld {{ release | default("") }} Release Notes

```{contents}
:local: true
```

::::{only} PreRelease

:::{warning}
These are in-progress notes for the upcoming LLVM {{ release | default("") }} release.
Release notes for previous releases can be found on
[the Download Page](https://releases.llvm.org/download.html).
:::
::::

## Introduction

This document contains the release notes for the lld linker, release {{ release | default("") }}.
Here we describe the status of lld, including major improvements
from the previous release. All lld releases may be downloaded
from the [LLVM releases web site](https://llvm.org/releases/).

## Non-comprehensive list of changes in this release

### ELF Improvements

* Added `--pass-plugin-arg=<plugin>,<arg>`, which passes `<arg>` to the pass plugin named `<plugin>`.
* `--mmap-output-file` and `--no-mmap-output-file` were swapped in LLVM 21 and 22.
  They now mean what they say again; the default behavior is unchanged.
* `--split-stack-adjust-size` now defaults to 1 MiB, as in gold, instead of
  16 KiB. x86-64 respects the option.
* Calls from `-fsplit-stack` code to code without it are supported on i386 and
  AArch64. On x86, the calling function may begin with an `endbr` instruction, a
  call of `__fentry__`, patchable NOPs, or an XRay sled. On AArch64, lld
  provides `__morestack_non_split`, which libgcc does not have there.
* A `-fsplit-stack` function now also gets more stack if it calls an ifunc, or in
  a shared library a function that no input file defines.
* A program with `-fsplit-stack` code is only marked as compatible with shadow
  stacks if `__morestack_non_split` in libgcc supports them.
* With `-fsplit-stack`, the stack of the main thread also grows if libgcc is from
  GCC 11 or older.

### Breaking changes

* On x86-64, large sections are now placed after `.bss` in the order `.ltext`, `.lrodata`, `.ldata`, `.lbss`, so that they do not sit between small sections or between small sections and the ELF header.
  `-z lrodata-after-bss` is the default and selects this order: compared with its previous behavior, `.ltext` moves after `.bss` and `.lbss` moves after `.ldata`.
  `-z nolrodata-after-bss` restores the previous default layout.

### COFF Improvements

* Non-standard section names prefixed with `.llvm.` or `llvm_` are no longer
  truncated to the 8-character COFF limit. These sections hold LLVM-specific
  metadata (such as GPU bitcode and offloading information) that are read from
  disk by LLVM tools and libraries using the COFF reader, not from the runtime
  image. Preserving their full names in the string table allows these tools to 
  reliably locate and access them.
* `lld-link` now emits the PDB FIXUP stream when linking with
  `/debug /debugtype:cv,fixup` or `/debug /profile`. The stream is present even
  when there are no fixup records, and can be inspected with
  `llvm-pdbutil dump --fixups`.
  The stream includes linker-generated import, delay-import, and export
  tables on both 32-bit and 64-bit targets, 64-bit delay-load thunks and
  dispatchers, and x64 delay-dispatcher unwind table references.

### MinGW Improvements

### MachO Improvements

* Added `--icf=relaxed_thunks` on arm64, which allows direct calls to bypass
  thunks and branch directly to the function body. This mode may affect debugger
  and tooling assumptions about function entry addresses.
* `-objc_category_merging` now implies `--check-category-conflicts`, reporting
  conflicting Objective-C category and class methods.
* Added `--pass-plugin-arg=<plugin>,<arg>`, as in ELF.
* `__objc_stubs` entries are now ordered by the priority of the sections that
  call them, so that stubs reached from prioritized code are laid out together.
  This applies whenever section priorities exist, such as with `-order_file`.
* Added support for Objective-C class-message stubs
  (`_objc_msgSendClass$<selector>$_OBJC_CLASS_$_<class>`), which load the
  class object, selector, and `objc_msgSend` target. Supported on arm64; other
  architectures report an error.

* Added `--warn-missing-subsections-via-symbols` and
  `--no-warn-missing-subsections-via-symbols` to lld to warn when input object
  files lack the `MH_SUBSECTIONS_VIA_SYMBOLS` flag, which prevents
  dead-stripping and subsection splitting.

### WebAssembly Improvements

* Added support for resolving and merging common data symbols (allocating them
  into .bss.common in executable/shared module links, or merging them with max
  size/alignment in relocatable -r links). See
  https://github.com/WebAssembly/tool-conventions/pull/267

#### Fixes
