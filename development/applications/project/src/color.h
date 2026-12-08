#ifndef _COLOR_H
#define _COLOR_H

#define RGB8_WHITE          255,255,255
#define RGB8_GREY           73,73,85
#define RGB8_BLACK          0,0,0
#define RGB8_PRIMARY_RED    255,0,0
#define RGB8_PRIMARY_GREEN  0,255,0
#define RGB8_PRIMARY_BLUE   0,0,255
#define RGB8_LIGHT_BLUE     0,109,255
#define RGB8_YELLOW         255,255,170
#define RGB8_PURPLE         109,109,255
#define RGB8_GREEN          0,146,85
#define RGB8_RED            182,0,0
#define RGB8_DARK_BLUE      0,0,170
#define RGB8_ORANGE         255,146,85
#define RGB8_BLUE_GREY      60,60,110

#define RGB8_TO_RGB_COLOR(red, green, blue) (struct rgb_color){.r=red, .g=green, .b=blue}

struct rgb_color{
    uint8_t r;
    uint8_t g;
    uint8_t b;
};


#define RGB_WHITE           {.r=255, .g=255, .b=255}
#define RGB_GREY            {.r=73,  .g=73,  .b=85}
#define RGB_BLACK           {.r=0,   .g=0,   .b=0}
#define RGB_PRIMARY_RED     {.r=255, .g=0,   .b=0}
#define RGB_PRIMARY_GREEN   {.r=0,   .g=255, .b=0}
#define RGB_PRIMARY_BLUE    {.r=0,   .g=0,   .b=255}
#define RGB_LIGHT_BLUE      {.r=0,   .g=109, .b=255}
#define RGB_YELLOW          {.r=255, .g=255, .b=170}
#define RGB_PURPLE          {.r=109, .g=109, .b=255}
#define RGB_GREEN           {.r=0,   .g=146, .b=85}
#define RGB_RED             {.r=182, .g=0,   .b=0}
#define RGB_DARK_BLUE       {.r=0,   .g=0,   .b=170}
#define RGB_ORANGE          {.r=255, .g=146, .b=85}
#define RGB_BLUE_GREY       {.r=60,  .g=60,  .b=110}

#endif // _COLOR_H