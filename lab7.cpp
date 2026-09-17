#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>

using namespace std;

// Быстрое возведение в степень по модулю
long long power(long long a, long long b, long long p)
{
    long long result = 1;

    while (b > 0)
    {
        if (b % 2 == 1)
            result = result * a % p;

        a = a * a % p;
        b /= 2;
    }

    return result;
}

// Генерация ключа через Диффи-Хеллмана
int generateKey()
{
    long long p = 257;
    long long g = 3;

    srand(static_cast<unsigned int>(time(nullptr)));

    int a = 2 + rand() % 100;
    int b = 2 + rand() % 100;

    long long A = power(g, a, p);
    long long B = power(g, b, p);

    long long K1 = power(B, a, p);
    long long K2 = power(A, b, p);

    cout << "Секретное число первого пользователя: " << a << endl;
    cout << "Секретное число второго пользователя: " << b << endl;
    cout << "Открытый ключ первого пользователя: " << A << endl;
    cout << "Открытый ключ второго пользователя: " << B << endl;

    if (K1 != K2)
    {
        cout << "Ошибка генерации ключа!" << endl;
        return -1;
    }

    int K = static_cast<int>(K1 % 256);

    cout << "Общий ключ K: " << K << endl;

    return K;
}

// Шифрование/расшифрование
void cryptFile(const string& inputName, const string& outputName, int K)
{
    ifstream input(inputName, ios::binary);
    ofstream output(outputName, ios::binary);

    if (!input)
    {
        cout << "Не удалось открыть входной файл!" << endl;
        return;
    }

    if (!output)
    {
        cout << "Не удалось создать выходной файл!" << endl;
        return;
    }

    char byte;

    while (input.get(byte))
    {
        unsigned char encrypted =
            static_cast<unsigned char>(byte) ^
            static_cast<unsigned char>(K);

        output.put(static_cast<char>(encrypted));
    }

    input.close();
    output.close();

    cout << "Готово!" << endl;
}

int main()
{
    setlocale(LC_ALL, "Russian");

    int mode;

    cout << "1 - Шифрование" << endl;
    cout << "2 - Расшифрование" << endl;
    cout << "Выберите режим: ";
    cin >> mode;

    string inputName;
    string outputName;

    cout << "Введите имя входного файла: ";
    cin >> inputName;

    cout << "Введите имя выходного файла: ";
    cin >> outputName;

    int choice;

    cout << endl;
    cout << "1 - Ввести ключ вручную" << endl;
    cout << "2 - Сгенерировать ключ через Диффи-Хеллмана" << endl;
    cout << "Выберите способ получения ключа: ";
    cin >> choice;

    int K;

    if (choice == 1)
    {
        cout << "Введите ключ K (0-255): ";
        cin >> K;

        if (K < 0 || K > 255)
        {
            cout << "Ошибка! Ключ должен быть от 0 до 255." << endl;
            return 1;
        }

        cout << "Используется ключ K = " << K << endl;
    }
    else if (choice == 2)
    {
        K = generateKey();

        if (K == -1)
            return 1;
    }
    else
    {
        cout << "Неверный выбор!" << endl;
        return 1;
    }

    cryptFile(inputName, outputName, K);

    return 0;
}
