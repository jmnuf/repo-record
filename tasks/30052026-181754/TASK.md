# Ignoring allocation failure when pushing to DA

## Metadata
STATUS: OPEN
PRIORITY: 50
TAGS: [bug, memory usage, list]

## Description

In some cases we are doing ciao_da_push but not handling when the pushing to the array fails which makes the gathering of tasks unreliable in some cases. Since we are loading entire task files into memory we probably need to figure out a graceful way of handling the allocation failure. We maybe should error if it happens and switch the file reading to mmap the file. We could also in some cases handle tasks in batches, or somehow handle certain things with a temporary file in the tasks folder.

Much to think about here
