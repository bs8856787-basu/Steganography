#ifndef TYPES_H
#define TYPES_H

// step 1 -> define user defined types
typedef unsigned int uint;

// step 2 -> define Status enum for function return values
typedef enum
{
    e_failure,   // indicates failure
    e_success    // indicates success
} Status;

// step 3 -> define OperationType enum for encode/decode operations
typedef enum
{
    e_encode,       // encode operation
    e_decode,       // decode operation
    e_unsupported   // unsupported operation
} OperationType;

#endif
