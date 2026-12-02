#include <iostream>
#include <string>

class ClientData
{
private:
    const std::string account_number;
    std::string pin;
    long int balance;
public:
    ClientData():
    account_number(""), pin(""), balance(0) {

    }



    ~ClientData();
};

ClientData::ClientData(/* args */)
{
}

ClientData::~ClientData()
{
}


int main() {


}