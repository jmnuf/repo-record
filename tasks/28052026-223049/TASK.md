# temp_strndup() reads past non-null-terminated input

## Metadata
STATUS: OPEN
PRIORITY: 30
TAGS: [bug]

## Description

temp_strndup() in rr_temp.h:32-38 uses strlen(cstr) which assumes null-terminated input. Its signature (takes size_t size) suggests it's meant for non-null-terminated Ciao_Vista slices, but strlen will read past the buffer in that case.

Currently not called anywhere in rr_temp.h, so it's a latent bug. Fix by using the passed size parameter instead of strlen, or remove the function if unused.
