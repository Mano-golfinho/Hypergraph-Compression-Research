#ifndef DIR_TYPES_H
#define DIR_TYPES_H

// Common structs for compression
struct DirVertex
{
    int ID;
    int outPosStart;
    int outPosEnd;
    int inPosStart;
    int inPosEnd;
};

struct DirHyperedge
{
    int ID;
    int tailPosStart;
    int tailPosEnd;
    int headPosStart;
    int headPosEnd;
};

#endif
