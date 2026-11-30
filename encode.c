#include <stdio.h>              // standard I/O functions
#include <string.h>             // string handling functions
#include <stdlib.h>             // malloc, free
#include "encode.h"             // encode-specific header
#include "common.h"             // shared definitions

/* Get image size from BMP header */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    fseek(fptr_image, 18, SEEK_SET);                // move to width offset
    fread(&width, sizeof(int), 1, fptr_image);      // read width
    printf("INFO: width = %u\n", width);
    fread(&height, sizeof(int), 1, fptr_image);     // read height
    printf("INFO: height = %u\n", height);
    return width * height * 3;                      // capacity = pixels * 3 bytes
}

/* Get file size */
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);                       // go to end
    uint size = ftell(fptr);                        // get position = size
    fseek(fptr, 0, SEEK_SET);                       // reset to start
    return size;
}

/* Validate input arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if (strstr(argv[2], ".bmp") != NULL)            // check source image extension
        encInfo->src_image_fname = argv[2];
    else
    {
        printf("ERROR: Source image must be a .bmp file\n");
        return e_failure;
    }

    char *dot = strrchr(argv[3], '.');              // check secret file extension
    if (dot != NULL)
    {
        encInfo->sec_fname = argv[3];
        strcpy(encInfo->extn_secret_file, dot);     // store extension
    }
    else
    {
        printf("ERROR: Secret file must have an extension\n");
        return e_failure;
    }

    if (argv[4] != NULL)                            // check stego image name
    {
        if (strstr(argv[4], ".bmp") != NULL)
            encInfo->stego_image_fname = argv[4];
        else
        {
            printf("ERROR: Stego image must be a .bmp file\n");
            return e_failure;
        }
    }
    else
        encInfo->stego_image_fname = "stego.bmp";   // default name

    return e_success;
}

/* Open files */
Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");   // source image
    if (!encInfo->fptr_src_image)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->sec_fname, "rb");            // secret file
    if (!encInfo->fptr_secret)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->sec_fname);
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb"); // stego image
    if (!encInfo->fptr_stego_image)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}

/* Check if image has enough capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

   unsigned int required_capacity = (strlen(MAGIC_STRING) * 8) + 32 +
                            (strlen(encInfo->extn_secret_file) * 8) + 32 +
                            (encInfo->size_secret_file * 8);

    return (encInfo->image_capacity > required_capacity) ? e_success : e_failure;
}

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];
    rewind(fptr_src_image);
    fread(buffer, 54, 1, fptr_src_image);
    fwrite(buffer, 54, 1, fptr_dest_image);
    return e_success;
}

/* Encode magic string */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];
    for ( size_t i = 0; i < strlen(magic_string); i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(magic_string[i], buffer);   // hide char in 8 bytes
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    return e_success;
}

/* Encode secret file extension size */
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(size, buffer);                  // hide size in 32 bytes
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

/* Encode secret file extension string */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];
    for (size_t i = 0; i < strlen(file_extn); i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(file_extn[i], buffer);
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }
    return e_success;
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(file_size, buffer);
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

/* Encode secret file data */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // allocate memory for secret file contents
    encInfo->secret_data = malloc(encInfo->size_secret_file);
    if (encInfo->secret_data == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return e_failure;
    }

    // read secret file data into encInfo->secret_data
    fread(encInfo->secret_data, 1, encInfo->size_secret_file, encInfo->fptr_secret);

    // encode each byte into image
    char buffer[8];
    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(encInfo->secret_data[i], buffer);
        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src) > 0)
        fwrite(&ch, 1, 1, fptr_dest);
    return e_success;
}

/* Encode one byte into 8 LSBs (LSB-first) */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        char bit = (data >> i) & 1;   // extract bit LSB-first
        image_buffer[i] &= 0xFE;      // clear LSB
        image_buffer[i] |= bit;       // set LSB
    }
    return e_success;
}

/* Encode integer size into 32 LSBs (LSB-first) */
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)
    {
        char bit = (size >> i) & 1;   // extract bit LSB-first
        imageBuffer[i] &= 0xFE;
        imageBuffer[i] |= bit;
    }
    return e_success;
}

/* Main encoding workflow */
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: Unable to open required files\n");
        return e_failure;
    }
    else
        printf("INFO: Files opened successfully\n");

    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Image does not have enough capacity to encode data\n");
        return e_failure;
    }
    else
        printf("INFO: Image has enough capacity\n");

    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    printf("INFO: BMP header copied successfully\n");

    // Encode magic string
    encode_magic_string(MAGIC_STRING, encInfo);

    // Encode secret file extension size
    encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo);

    // Encode secret file extension
    encode_secret_file_extn(encInfo->extn_secret_file, encInfo);

    // Encode secret file size
    encode_secret_file_size(encInfo->size_secret_file, encInfo);

    // Encode secret file data
    encode_secret_file_data(encInfo);

    // Copy remaining image data
    copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);

    return e_success;
}   // <-- this closing brace fixes the error
