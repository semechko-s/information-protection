#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>

using namespace std;

// Возведение в степень по модулю
long long power(long long a, long long b, long long p)
{
    long long r = 1;

    while (b > 0)
    {
        if (b % 2 == 1)
            r = r * a % p;

        a = a * a % p;
        b /= 2;
    }

    return r;
}

// Проверка простого числа
bool prime(long long n)
{
    if (n < 2)
        return false;

    for (long long i = 2; i <= sqrt(n); i++)
    {
        if (n % i == 0)
            return false;
    }

    return true;
}

int main()
{
    setlocale(LC_ALL, "Russian");

    long long p, g, Cb, Db;
    int mode, action;

    cout << "Шифр Эль-Гамаля\n\n";

    // -----------------------------
    // Ввод или генерация параметров
    // -----------------------------

    cout << "1 - ввести параметры\n";
    cout << "2 - сгенерировать параметры\n";
    cout << "Выбор: ";
    cin >> mode;

    if (mode == 1)
    {
        cout << "\np = ";
        cin >> p;

        cout << "g = ";
        cin >> g;

        cout << "Cb = ";
        cin >> Cb;

        if (!prime(p) || p <= 256)
        {
            cout << "Ошибка! p должно быть простым и больше 256.\n";
            return 1;
        }

        if (g <= 1 || g >= p)
        {
            cout << "Ошибка! Неверное значение g.\n";
            return 1;
        }

        if (Cb <= 1 || Cb >= p - 1)
        {
            cout << "Ошибка! Cb должно быть от 2 до p-2.\n";
            return 1;
        }
    }
    else
    {
        // Для простоты используем готовые параметры
        p = 257;
        g = 3;

        // Случайное Cb
        srand(time(0));
        Cb = 2 + rand() % (p - 3);
    }

    // Открытый ключ
    Db = power(g, Cb, p);

    cout << "\nПараметры:\n";
    cout << "p  = " << p << endl;
    cout << "g  = " << g << endl;
    cout << "Cb = " << Cb << endl;
    cout << "Db = " << Db << endl;

    // -----------------------------
    // Выбор операции
    // -----------------------------

    cout << "\n1 - зашифровать\n";
    cout << "2 - расшифровать\n";
    cout << "Выбор: ";
    cin >> action;

    string input, output;

    cout << "\nВходной файл: ";
    cin >> input;

    cout << "Выходной файл: ";
    cin >> output;

    ifstream fin(input, ios::binary);
    ofstream fout(output, ios::binary);

    if (!fin)
    {
        cout << "Ошибка открытия входного файла!\n";
        return 1;
    }

    if (!fout)
    {
        cout << "Ошибка создания выходного файла!\n";
        return 1;
    }

    // -----------------------------
    // ШИФРОВАНИЕ
    // -----------------------------

    if (action == 1)
    {
        unsigned char byte;

        while (fin.read((char*)&byte, 1))
        {
            long long M = byte;

            // Случайное число k
            long long k = 2 + rand() % (p - 3);

            // r = g^k mod p
            long long r = power(g, k, p);

            // e = M * Db^k mod p
            long long e =
                M * power(Db, k, p) % p;

            // Записываем r
            fout.put((unsigned char)(r / 256));
            fout.put((unsigned char)(r % 256));

            // Записываем e
            fout.put((unsigned char)(e / 256));
            fout.put((unsigned char)(e % 256));
        }

        cout << "\nФайл успешно зашифрован!\n";
    }

    // -----------------------------
    // РАСШИФРОВАНИЕ
    // -----------------------------

    else if (action == 2)
    {
        unsigned char a, b, c, d;

        while (fin.read((char*)&a, 1))
        {
            // Читаем ещё 3 байта
            if (!fin.read((char*)&b, 1) ||
                !fin.read((char*)&c, 1) ||
                !fin.read((char*)&d, 1))
            {
                cout << "Ошибка: зашифрованный файл повреждён!\n";
                return 1;
            }

            // Восстанавливаем r
            long long r =
                (long long)a * 256 + b;

            // Восстанавливаем e
            long long e =
                (long long)c * 256 + d;

            // s = r^Cb mod p
            long long s =
                power(r, Cb, p);

            // Обратное к s:
            // s^(-1) = s^(p-2) mod p
            long long inverse =
                power(s, p - 2, p);

            // M = e * s^(-1) mod p
            long long M =
                e * inverse % p;

            fout.put((unsigned char)M);
        }

        cout << "\nФайл успешно расшифрован!\n";
    }

    else
    {
        cout << "Неверный выбор!\n";
    }

    fin.close();
    fout.close();

    return 0;
}
