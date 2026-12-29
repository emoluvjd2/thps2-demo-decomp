# Sources of evidence

## What the source is made from

- the demo's executable and data
- the demo's debug symbols, `MAIN.SYM`
- other released versions of the game, for functions that the demo leaves out
- Sony's Psy-Q headers and libraries
- experiments with the compiler, the assembler and the linker that can be repeated

## What is not used

Leaked or recovered original source, parts of it, and editor or project files.
That such a file is public doesn't mean that it may be used. There is one
exception, for names only.

## Names from the PC beta

A PC beta of June 16, 2000 has some of the developers' source files, and an
editor's list of names, among its game files. By the time their names were used,
the rebuilt executable was already identical to the demo's. This is how it was done:

- Two readers compared those files with this source and wrote lists of names:
  variables, members, constants, macros, functions, types and labels. The lists
  hold no code and no comments.
- Another worker changed this source from the lists alone, without opening the
  files.
- The names replaced names that had been made up. A name from the debug symbols
  or from Sony's headers always stayed.
- A name that would mislead here was not taken, even when it is genuine.

The new names changed no byte of the result, so the match doesn't rest on
those files.

## Earlier contact with the same files

Copies of some of these files have been published on GitHub. Parts of three of
them were read early in this project, and the list of names was searched for six
units. In 2026 an audit went through each result that could have come from that.
Each was worked out again from the permitted evidence, starting from the source
as it was before, or it was removed.
