#include "App_SelfTest.h"

void main(void)
{
    AppSelfTest_Init();

    while (1)
    {
        AppSelfTest_Loop();
    }
}
