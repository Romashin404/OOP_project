#include <iostream>
#include <string>
#include <limits>
#include <vector>
#include <sstream>

class BankAccount {
    private:
        std::string card_holder;
        const std::string card_number;
        std::string pin;
        int balance = 0;
        std::vector<std::string> history;
    public:
        BankAccount(std::string holder, std::string number, std::string pin_in) 
            : card_holder(holder), card_number(number), pin(pin_in) {
        }

        int getBalance() const {
            return balance;
        }

        bool deposit(int amount) {
            if (amount <= 0) {
                return false;
            }
            else if (amount > (std::numeric_limits<int>::max() - balance)) {
                return false;
            }
            else {
                balance += amount;
                history.push_back("Пополнение: " + std::to_string(amount) + " руб. Баланс: " + std::to_string(balance) + " руб.");
                return true;
            }
        }

        bool withdraw(int amount) {
            if (amount <= 0 || amount > balance) {
                return false;
            }
            else {
                balance -= amount;
                history.push_back("Снятие: " + std::to_string(amount) + " руб. Баланс: " + std::to_string(balance) + " руб.");
                return true;
            }
        }

        const std::vector<std::string>& getHistory() const {
            return history;
        }

        bool authenticate(const std::string& number, const std::string& pin_in) const {
            if (number == card_number && pin_in == pin) {
                return true;
            }
            else {
                return false;
            }
        }

        std::string getCardHolder() const {
            return card_holder;
        }
};

int main() {
    BankAccount user("MICHAIL OVSYANNIKOV", "1234567890123456", "1234");

    std::string number = "";
    std::cout << "Введите номер карты: ";
    std::cin >> number;

    std::string pin_in = "";
    std::cout << "Введите пин-код: ";
    std::cin >> pin_in;

    if (user.authenticate(number, pin_in)) {
        std::cout << "Здравствуйте, " << user.getCardHolder() << "!\n" << "Ваш баланс: " << user.getBalance() << " руб.";
        bool exit = false;

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        while (exit == false) {
            int command = 0;
            std::string commandtext = "";
            std::cout << "\nМЕНЮ \n\n1. Посмотреть баланс \n\n2. Снять деньги \n\n3. Пополнить счёт \n\n4. Журнал операций \n\n0. Выйти \n\nВыберите действие: ";
            
            if (!std::getline(std::cin, commandtext)) {
                break;
            } 
            else {
                
            }

            std::cout << "\n";

            if (std::cin.fail()) {
                if (std::cin.eof()) {
                    break;
                }
                else {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "Введите номер команды числом \n";
                    continue;
                }
            }

            switch(command) {
                case 1: 
                    std::cout << "Ваш баланс: " << user.getBalance() << " руб.";
                    break;

                case 2: {
                    int amount = 0;
                    std::cout << "Введите сумму для снятия: ";
                    std::cin >> amount;
                    std::cout << "\n";

                    if (std::cin.fail()) {
                        if (std::cin.eof()) {
                            return 0;
                        }
                        else {
                            std::cin.clear();
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cout << "Введите сумму целым числом \n";
                            continue;
                        }
                    }

                    if (user.withdraw(amount)) {
                        std::cout << "Вы успешно сняли " << amount << " руб. Ваш текущий баланс: " << user.getBalance() << " руб. \n";
                    }
                    else {
                        std::cout << "Недостаточно средств или сумма некорректна. Ваш текущий баланс: " << user.getBalance() << " руб. \n";
                    }
                    break;
                }

                case 3:
                {
                    int deposit = 0;

                    std::cout << "Введите сумму пополнения: ";
                    std::cin >> deposit;
                    std::cout << "\n";

                    if (std::cin.fail()) {
                        if (std::cin.eof()) {
                            return 0;
                        }
                        else {
                            std::cin.clear();
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                            std::cout << "Введите сумму целым числом \n";
                            continue;
                        }
                    }

                    if (user.deposit(deposit)) {
                        std::cout << "Вы успешно пополнили счет на " << deposit << " руб. Ваш текущий баланс: " << user.getBalance() << " руб. \n";
                    }
                    else {
                        std::cout << "Сумма должна быть положительной";
                    }
                    break;
                }
                
                case 4:
                    std::cout << "Журнал операций: \n\n";
                    if (user.getHistory().empty()) {
                        std::cout << "Журнал пуст";
                    }
                    else {
                        for (const auto& s : user.getHistory()) {
                            std::cout << s << "\n";
                        }
                    }
                    break;

                case 0:
                    std::cout << "До свидания!";
                    exit = true;
                    break;
                default:
                    std::cout << "Неизвестная команда";
                    break;
            }
        }
    }
    else {
        std::cout << "Неверный PIN или номер карты";
    }
}