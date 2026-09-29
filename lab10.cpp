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

// Обратное число
long long inverse(long long a, long long m)
{
    for (long long x = 1; x < m; x++)
    {
        if (a * x % m == 1)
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

// Получаем число из хеша
long long getHash(vector<unsigned char> hash, long long q)
{
    long long h = 0;

    for (unsigned char byte : hash)
        h = (h * 256 + byte) % q;

    if (h == 0)
        h = 1;

    return h;
}

// Подписание
void sign(string fileName, string signatureName)
{
    long long p = 467;
    long long q = 233;
    long long a = 4;

    // Секретный ключ
    long long x = 127;

    vector<unsigned char> hash = hashFile(fileName);

    if (hash.empty())
        return;

    long long h = getHash(hash, q);

    random_device rd;
    mt19937 gen(rd());

    long long k = 1 + gen() % (q - 1);

    // r
    long long r = power(a, k, p) % q;

    // s
    long long s = (x * r + k * h) % q;

    ofstream out(signatureName);

    if (!out)
    {
        cout << "Не удалось создать файл подписи\n";
        return;
    }

    out << r << " " << s << endl;

    cout << "Файл подписан\n";
}

// Проверка
void verify(string fileName, string signatureName)
{
    long long p = 467;
    long long q = 233;
    long long a = 4;

    // Секретный ключ
    long long x = 127;

    // Открытый ключ
    long long y = power(a, x, p);

    vector<unsigned char> hash = hashFile(fileName);

    if (hash.empty())
        return;

    long long h = getHash(hash, q);

    ifstream in(signatureName);

    if (!in)
    {
        cout << "Не удалось открыть файл подписи\n";
        return;
    }

    long long r, s;
    in >> r >> s;

    // v = h^(-1) mod q
    long long v = inverse(h, q);

    // z1 и z2
    long long z1 = s * v % q;
    long long z2 = (q - r) * v % q;

    // Проверка
    long long u =
        power(a, z1, p) *
        power(y, z2, p) % p;

    u = u % q;

    if (u == r)
        cout << "Подпись ВЕРНА\n";
    else
        cout << "Подпись НЕВЕРНА\n";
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
        sign(file, signature);
    else if (choice == 2)
        verify(file, signature);
    else
        cout << "Неверный выбор\n";

    return 0;
}

