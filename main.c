#include <stdio.h>
#include <string.h>

#include "view.h"
#include "edit.h"

int main(int argc, char *argv[])
{
    MP3Info mp3;
    EditInfo edit;

    if (argc < 2)
    {
        printf("ERROR: Invalid arguments\n");
        return 0;
    }

    /* VIEW */

    if (strcmp(argv[1], "-v") == 0)
    {
        if (argc != 3)
        {
            printf("Usage: ./a.out -v Panja.mp3\n");
            return 0;
        }

        printf("You selected view option\n");

        mp3.filename = argv[2];

        view_tag(&mp3);
    }

    /* EDIT */

    else if (strcmp(argv[1], "-e") == 0)
    {
        if (argc != 5)
        {
            printf("Usage: ./a.out -e Panja.mp3 -t \"New Title\"\n");
            return 0;
        }

        edit.filename = argv[2];
        edit.new_value = argv[4];

        if (strcmp(argv[3], "-t") == 0)
        {
            edit.tag = "TIT2";
        }
        else if (strcmp(argv[3], "-a") == 0)
        {
            edit.tag = "TPE1";
        }
        else if (strcmp(argv[3], "-A") == 0)
        {
            edit.tag = "TALB";
        }
        else if (strcmp(argv[3], "-y") == 0)
        {
            edit.tag = "TYER";
        }
        else if (strcmp(argv[3], "-g") == 0)
        {
            edit.tag = "TCON";
        }
        else
        {
            printf("ERROR: Invalid modifier\n");
            return 0;
        }

        printf("You selected edit option\n");

        edit_tag(&edit);
    }

    /* HELP */

    else if (strcmp(argv[1], "-h") == 0)
    {
        printf("\nMP3 TAG READER\n\n");

        printf("View:\n");
        printf("./a.out -v Panja.mp3\n\n");

        printf("Edit:\n");
        printf("./a.out -e Panja.mp3 -t \"New Title\"\n");
        printf("./a.out -e Panja.mp3 -a \"New Artist\"\n");
        printf("./a.out -e Panja.mp3 -A \"New Album\"\n");
        printf("./a.out -e Panja.mp3 -y \"2026\"\n");
        printf("./a.out -e Panja.mp3 -g \"Rock\"\n");
    }

    else
    {
        printf("ERROR: Invalid option\n");
    }

    return 0;
}