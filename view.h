#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>

typedef struct
{
    FILE *fptr_mp3;
    char *filename;

} MP3Info;

void view_tag(MP3Info *mp3);

#endif