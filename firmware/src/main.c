#include "App_Terminal.h"

void main(void)
{
    AppTerminal_Init();

    while (1)
    {
        AppTerminal_Loop();
    }
}
