union bit_field1 {
    int n;

    struct bit
        {
        unsigned bit1	: 1;
        unsigned bit2	: 1;
        unsigned bit3	: 1;
        unsigned bit4	: 1;
        unsigned bit5	: 1;
        unsigned bit6	: 1;
        unsigned bit7	: 1;
        unsigned bit8	: 1;
        unsigned bit9	: 1;
        unsigned bit10	: 1;
        unsigned bit11	: 1;
        unsigned bit12	: 1;
        unsigned bit13	: 1;
        unsigned bit14	: 1;
        unsigned bit15	: 1;
        unsigned bit16	: 1;
        unsigned bit17	: 1;
        unsigned bit18	: 1;
        unsigned bit19	: 1;
        unsigned bit20	: 1;
        unsigned bit21	: 1;
        unsigned bit22	: 1;
        unsigned bit23	: 1;
        unsigned bit24	: 1;
        unsigned bit25	: 1;
        unsigned bit26	: 1;
        unsigned bit27	: 1;
        unsigned bit28	: 1;
        unsigned bit29	: 1;
        unsigned bit30	: 1;
        unsigned bit31	: 1;
        unsigned bit32	: 1;
        } bit;
} num_2x;

_snprintf(buf, 50, "%d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d %d%d%d%d%d%d%d%d", 
            num_2x.bit.bit32, num_2x.bit.bit31, num_2x.bit.bit30, num_2x.bit.bit29, num_2x.bit.bit28, num_2x.bit.bit27, num_2x.bit.bit26, num_2x.bit.bit25, 
            num_2x.bit.bit24, num_2x.bit.bit23, num_2x.bit.bit22, num_2x.bit.bit21, num_2x.bit.bit20, num_2x.bit.bit19, num_2x.bit.bit18, num_2x.bit.bit17,
            num_2x.bit.bit16, num_2x.bit.bit15, num_2x.bit.bit14, num_2x.bit.bit13, num_2x.bit.bit12, num_2x.bit.bit11, num_2x.bit.bit10, num_2x.bit.bit9,
            num_2x.bit.bit8, num_2x.bit.bit7, num_2x.bit.bit6, num_2x.bit.bit5, num_2x.bit.bit4, num_2x.bit.bit3, num_2x.bit.bit2, num_2x.bit.bit1);

