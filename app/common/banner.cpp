#include "banner.h"

#include <iostream>

using namespace std;

void printBanner(const QString& version)
{
    cout << endl;
    cout << "███████╗██╗ ██████╗ ███╗   ██╗███████╗██████╗ " << endl;
    cout << "██╔════╝██║██╔════╝ ████╗  ██║██╔════╝██╔══██╗" << endl;
    cout << "███████╗██║██║  ███╗██╔██╗ ██║█████╗  ██████╔╝" << endl;
    cout << "╚════██║██║██║   ██║██║╚██╗██║██╔══╝  ██╔══██╗" << endl;
    cout << "███████║██║╚██████╔╝██║ ╚████║███████╗██║  ██║" << endl;
    cout << "╚══════╝╚═╝ ╚═════╝ ╚═╝  ╚═══╝╚══════╝╚═╝  ╚═╝" << endl;
    cout << "Version: " << version.toLocal8Bit().data() << endl;
    cout << endl;
}
