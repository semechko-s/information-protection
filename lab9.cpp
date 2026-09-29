#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <openssl/sha.h>

using namespace std;

// a^b mod m
long long power(long long a, long long b, long long m)
{
    long long result = 1;

    while (b > 0)
    {
        if (b % 2 == 1)
            result = result * a % m;

        a = a * a % m;
        b /= 2;
    }

    return result;
}

// НОД
long long gcd(long long a, long long b)
{
    while (b != 0)
    {
        long long temp = a % b;
        a = b;
        b = temp;
    }

    return a;
}

// Обратное число: a^(-1) mod m
long long inverse(long long a, long long m)
{
    for (long long x = 1; x < m; x++)
    {
        if ((a * x) % m == 1)
            return x;
    }

    return -1;
}

// SHA-256 файла
vector<unsigned char> hashFile(string name)
{
    ifstream file(name, ios::binary);

    if (!file)
    {
        cout << "Не удалось открыть файл\n";
        return {};
    }

    SHA256_CTX ctx;
    SHA256_Init(&ctx);

    char buffer[1024];

    while (file.read(buffer, sizeof(buffer)))
        SHA256_Update(&ctx, buffer, sizeof(buffer));

    SHA256_Update(&ctx, buffer, file.gcount());

    unsigned char hash[SHA256_DIGEST_LENGTH];

    SHA256_Final(hash, &ctx);

    return vector<unsigned char>(
        hash,
        hash + SHA256_DIGEST_LENGTH
    );
}

// Подписание файла
void sign(string fileName, string signatureName)
{
    // Параметры Эль-Гамаля
    long long p = 467;
    long long g = 2;

    // Секретный ключ
    long long x = 127;

    // Открытый ключ
    long long y = power(g, x, p);

    vector<unsigned char> hash =
        hashFile(fileName);

    if (hash.empty())
        return;

    ofstream out(signatureName);

    if (!out)
    {
        cout << "Не удалось создать файл подписи\n";
        return;
    }

    random_device rd;
    mt19937 gen(rd());

    // Подписываем каждый байт хеша отдельно
    for (unsigned char byte : hash)
    {
        long long m = byte;

        // Случайное k, взаимно простое с p - 1
        long long k;

        do
        {
            k = 2 + gen() % (p - 3);
        }
        while (gcd(k, p - 1) != 1);

        // r = g^k mod p
        long long r = power(g, k, p);

        // k^(-1) mod (p - 1)
        long long kInv = inverse(k, p - 1);

        // s = k^(-1) * (m - x*r) mod (p - 1)
        long long s =
            kInv * (m - x * r) % (p - 1);

        if (s < 0)
            s += p - 1;

        // Сохраняем пару r, s
        out << r << ' ' << s << '\n';
    }

    cout << "Файл подписан\n";
}

// Проверка подписи
void verify(string fileName, string signatureName)
{
    // Открытые параметры
    long long p = 467;
    long long g = 2;

    // Секретный ключ
    long long x = 127;

    // Открытый ключ
    long long y = power(g, x, p);

    vector<unsigned char> hash =
        hashFile(fileName);

    if (hash.empty())
        return;

    ifstream in(signatureName);

    if (!in)
    {
        cout << "Не удалось открыть файл подписи\n";
        return;
    }

    // SHA-256 содержит 32 байта
    for (int i = 0; i < 32; i++)
    {
        long long r;
        long long s;

        if (!(in >> r >> s))
        {
            cout << "Подпись НЕВЕРНА\n";
            return;
        }

        long long m = hash[i];

        // g^m mod p
        long long left =
            power(g, m, p);

        // y^r * r^s mod p
        long long right =
            power(y, r, p) *
            power(r, s, p) % p;

        if (left != right)
        {
            cout << "Подпись НЕВЕРНА\n";
            return;
        }
    }

    cout << "Подпись ВЕРНА\n";
}

int main()
{
    int choice;

    cout << "1 - Подписать файл\n";
    cout << "2 - Проверить подпись\n";
    cout << "Выберите действие: ";
    cin >> choice;

    string file;
    string signature;

    cout << "Имя файла: ";
    cin >> file;

    cout << "Имя файла подписи: ";
    cin >> signature;

    if (choice == 1)
    {
        sign(file, signature);
    }
    else if (choice == 2)
    {
        verify(file, signature);
    }
    else
    {
        cout << "Неверный выбор\n";
    }

    return 0;
}
