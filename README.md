# MP3 Tag Reader and Editor

A small C program that shows and changes the details stored inside an MP3 song file.

## What are MP3 tags?

Every MP3 file stores some extra information about the song, such as:

- Title
- Artist
- Album
- Year
- Genre
- Comments

This information is called "tags" (ID3 tags). This program lets you read them and change them.

## What this program can do

- Show the tag details of an MP3 file
- Change the tag details of an MP3 file

## Files in this project

- `main.c` - starts the program and reads your command
- `view.c` and `view.h` - code to show the tags
- `edit.c` and `edit.h` - code to change the tags
- `types.h` - common definitions used by the other files
- `Panja.mp3` - a sample song you can use to test

## How to use it

Step 1: Compile the program

```
gcc *.c -o mp3_tag_reader
```

Step 2: Show the tags of a song

```
./mp3_tag_reader -v Panja.mp3
```

Step 3: Change a tag (example: change the title)

```
./mp3_tag_reader -e -t "New Title" Panja.mp3
```

## What I learned

- How MP3 tag data is stored inside a file
- How to read and write binary files in C
- How to use structures, pointers and command line arguments

## Author

Karthik Sai
