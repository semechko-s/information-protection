#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>

using namespace std;

// a^b mod m
long long power(long long a, long long b, long long m)
{
    long long r = 1;

    while (b > 0)
    {
        if (b % 2 == 1)
            r = r * a % m;

        a = a * a % m;
        b /= 2;
    }

    return r;
}

// НОД
long long gcd(long long a, long long b)
{
    while (b != 0)
    {
        long long t = a % b;
        a = b;
        b = t;
    }

    return a;
}

// Обратное число
long long inverse(long long a, long long m)
{
    for (long long x = 1; x < m; x++)
    {
        if ((a * x) % m == 1)
            return x;
    }

    return 0;
}

// Проверка простого числа
bool prime(long long n)
{
    if (n < 2)
        return false;

    for (long long i = 2; i * i <= n; i++)
    {
        if (n % i == 0)
            return false;
    }

    return true;
}

int main()
{
    setlocale(LC_ALL, "Russian");

    long long p, q;
    long long n, phi;
    long long Cb, Db;

    int mode, action;

    srand(time(0));

    cout << "Шифр RSA\n\n";

    // -------------------------
    // Ввод или генерация
    // -------------------------

    cout << "1 - ввести параметры\n";
    cout << "2 - сгенерировать параметры\n";
    cout << "Выбор: ";
    cin >> mode;

    // -------------------------
    // Ввод параметров
    // -------------------------

    if (mode == 1)
    {
        cout << "\np = ";
        cin >> p;

        cout << "q = ";
        cin >> q;

        cout << "Db = ";
        cin >> Db;

        n = p * q;
        phi = (p - 1) * (q - 1);

        // Находим открытый ключ
        Cb = inverse(Db, phi);
    }

    // -------------------------
    // Генерация параметров
    // -------------------------

    else
    {
        // Простые числа
        p = 17;
        q = 19;

        // n должно быть больше 255
        n = p * q;

        // Функция Эйлера
        phi = (p - 1) * (q - 1);

        // Закрытый ключ
        Db = 5;

        // Открытый ключ
        Cb = inverse(Db, phi);
    }

    cout << "\nПараметры RSA:\n";
    cout << "p   = " << p << endl;
    cout << "q   = " << q << endl;
    cout << "n   = " << n << endl;
    cout << "phi = " << phi << endl;
    cout << "Cb  = " << Cb << endl;
    cout << "Db  = " << Db << endl;

    // -------------------------
    // Выбор действия
    // -------------------------

    cout << "\n1 - зашифровать\n";
    cout << "2 - расшифровать\n";
    cout << "Выбор: ";
    cin >> action;

    string input, output;

    cout << "\nВходной файл: ";
    cin >> input;

    cout << "Выходной файл: ";
    cin >> output;

    // -------------------------
    // ШИФРОВАНИЕ
    // -------------------------

    if (action == 1)
    {
        ifstream fin(input, ios::binary);
        ofstream fout(output, ios::binary);

        if (!fin || !fout)
        {
            cout << "Ошибка открытия файла!\n";
            return 1;
        }

        // Сохраняем параметры в файл
        fout.write((char*)&p, sizeof(p));
        fout.write((char*)&q, sizeof(q));
        fout.write((char*)&Db, sizeof(Db));

        unsigned char byte;

        while (fin.read((char*)&byte, 1))
        {
            long long M = byte;

            // C = M^Cb mod n
            long long C =
                power(M, Cb, n);

            // Сохраняем зашифрованное число
            fout.write((char*)&C, sizeof(C));
        }

        fin.close();
        fout.close();

        cout << "\nФайл успешно зашифрован!\n";
    }

    // -------------------------
    // РАСШИФРОВАНИЕ
    // -------------------------

    else if (action == 2)
    {
        ifstream fin(input, ios::binary);
        ofstream fout(output, ios::binary);

        if (!fin || !fout)
        {
            cout << "Ошибка открытия файла!\n";
            return 1;
        }

        // Читаем параметры из файла
        fin.read((char*)&p, sizeof(p));
        fin.read((char*)&q, sizeof(q));
        fin.read((char*)&Db, sizeof(Db));

        n = p * q;

        cout << "\nПараметры из файла:\n";
        cout << "p  = " << p << endl;
        cout << "q  = " << q << endl;
        cout << "Db = " << Db << endl;

        long long C;

        while (fin.read((char*)&C, sizeof(C)))
        {
            // M = C^Db mod n
            long long M =
                power(C, Db, n);

            fout.put((unsigned char)M);
        }

        fin.close();
        fout.close();

        cout << "\nФайл успешно расшифрован!\n";
    }

    return 0;
}
