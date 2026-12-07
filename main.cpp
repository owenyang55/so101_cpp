#include <iostream>
#include "serialPort/SerialPort.hpp"
using namespace std;

int main(int argc, char* argv[]){
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <serial-device>\n";
        return 1;
    }
    const string device_path = argv[1];

    try
    {
        SerialPort port(device_path);

        cout << "success" << device_path << endl;

    }catch(const exception& e){
        cerr << "failed" << device_path << e.what() << endl;
        return 1;
    }

    cout<<"HELLO NANO" << "\n";
    return 0;
}