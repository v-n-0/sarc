#include "app/ConsoleApp.h"

#include <windows.h>

int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    ConsoleApp app;
    app.Run();
    
    return 0;
}
 