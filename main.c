#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("ERROR: Insufficient arguments\n");
        return e_failure;
    }

    OperationType op_type = check_operation_type(argv[1]);

    if (op_type == e_encode)
    {
        EncodeInfo encInfo;

        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("INFO: Validation successful\n");

            if (do_encoding(&encInfo) == e_success)
            {
                printf("INFO: Encoding completed successfully\n");
            }
            else
            {
                printf("ERROR: Encoding failed\n");
                return e_failure;
            }
        }
        else
        {
            printf("ERROR: Validation failed\n");
            return e_failure;
        }
    }
    else if (op_type == e_decode)
    {
        DecodeInfo decInfo;

        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("INFO: Validation successful\n");

            if (do_decoding(&decInfo) == e_success)
            {
                printf("INFO: Decoding completed successfully\n");
                printf("Decoded message written to: %s\n", decInfo.output_fname);
            }
            else
            {
                printf("ERROR: Decoding failed\n");
                return e_failure;
            }
        }
        else
        {
            printf("ERROR: Validation failed\n");
            return e_failure;
        }
    }
    else
    {
        printf("ERROR: Unsupported operation\n");
        return e_failure;
    }

    return 0;
}

OperationType check_operation_type(char *symbol)
{
    if (strcmp(symbol, "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(symbol, "-d") == 0)
    {
        return e_decode;
    }

    return e_unsupported;
}
