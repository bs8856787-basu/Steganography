#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "common.h"


// Prototypes for helper functions
char decode_byte_from_lsb(char *image_buffer);
int decode_size_from_lsb(char *imageBuffer);

/* Read and validate decode args */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (strstr(argv[2], ".bmp") != NULL)
        decInfo->stego_image_fname = argv[2];
    else
    {
        printf("ERROR: Stego image must be a .bmp file\n");
        return e_failure;
    }

    if (argv[3] != NULL)
        decInfo->output_fname = argv[3];
    else
        decInfo->output_fname = "output.txt";   // default

    return e_success;
}

/* Open files */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (!decInfo->fptr_stego_image)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "w");
    if (!decInfo->fptr_output)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);
        return e_failure;
    }

    return e_success;
}

/* Skip BMP header */
void skip_bmp_header(FILE *fptr_image)
{
    fseek(fptr_image, 54, SEEK_SET);
}

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    char magic[strlen(MAGIC_STRING) + 1];
    for (size_t i = 0; i < strlen(MAGIC_STRING); i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        magic[i] = decode_byte_from_lsb(buffer);
    }
    magic[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(magic, MAGIC_STRING) != 0)
    {
        printf("ERROR: Magic string mismatch\n");
        return e_failure;
    }
    return e_success;
}

/* Decode secret file extension size */
int decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, decInfo->fptr_stego_image);
    return decode_size_from_lsb(buffer);
}

/* Decode secret file extension */
Status decode_secret_file_extn(char *extn, int size, DecodeInfo *decInfo)
{
    char buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        extn[i] = decode_byte_from_lsb(buffer);
    }
    extn[size] = '\0';
    return e_success;
}

/* Decode secret file size */
long decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, decInfo->fptr_stego_image);
    return decode_size_from_lsb(buffer);
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo, long size)
{
    char buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        char ch = decode_byte_from_lsb(buffer);
        fputc(ch, decInfo->fptr_output);
    }
    return e_success;
}

/* Decode one byte from 8 LSBs */
char decode_byte_from_lsb(char *image_buffer)
{
    char data = 0;
    for (int i = 0; i < 8; i++)
    {
        char bit = image_buffer[i] & 1;
        data |= (bit << i);
    }
    return data;
}

/* Decode integer size from 32 LSBs */
int decode_size_from_lsb(char *imageBuffer)
{
    int size = 0;
    for (int i = 0; i < 32; i++)
    {
        char bit = imageBuffer[i] & 1;
        size |= (bit << i);
    }
    return size;
}

/* Main decoding workflow */
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) == e_failure)
        return e_failure;

    skip_bmp_header(decInfo->fptr_stego_image);

    if (decode_magic_string(decInfo) == e_failure)
        return e_failure;

    int extn_size = decode_secret_file_extn_size(decInfo);

    char extn[extn_size + 1];
    decode_secret_file_extn(extn, extn_size, decInfo);

    long file_size = decode_secret_file_size(decInfo);

    decode_secret_file_data(decInfo, file_size);

    printf("INFO: Decoding completed successfully\n");
    return e_success;
}
