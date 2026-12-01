#ifndef EDIT_H
#define EDIT_H

#include <stdio.h>

typedef struct
{
    FILE *fptr_mp3;
    char *filename;
    char *tag;
    char *new_value;

} EditInfo;

void edit_tag(EditInfo *edit);

#endif