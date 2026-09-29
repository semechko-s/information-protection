#include <iostream>
#include <fstream>
#include <vector>
#include <openssl/sha.h>

// g++ -Wall -Werror -Wno-deprecated-declarations lab8.cpp -o lab8 -lcrypto

using namespace std;

// a^b mod m
long long power(long long a, long long b, long long m)
{
    long long result = 1;

    while (b > 0)
    {
        if (b % 2)
            result = result * a % m;

        a = a * a % m;
        b /= 2;
    }

    return result;
}

// SHA-256 файла
vector<unsigned char> hashFile(string name)
{
    ifstream file(name, ios::binary);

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

// Подпись
void sign(string fileName, string signatureName)
{
    // RSA параметры
    long long p = 61;
    long long q = 53;

    long long n = p * q;                 // 3233
    long long d = 2753;                  // секретный ключ

    vector<unsigned char> hash =
        hashFile(fileName);

    ofstream out(signatureName);

    for (unsigned char byte : hash)
    {
        long long s =
            power(byte, d, n);

        out << s << ' ';
    }

    cout << "Файл подписан\n";
}

// Проверка
void verify(string fileName, string signatureName)
{
    // RSA параметры
    long long n = 3233;
    long long e = 17;

    vector<unsigned char> hash =
        hashFile(fileName);

    ifstream in(signatureName);

    for (int i = 0; i < 32; i++)
    {
        long long s;

        in >> s;

        long long byte =
            power(s, e, n);

        if (byte != hash[i])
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
    cin >> choice;

    string file;
    string signature;

    cout << "Имя файла: ";
    cin >> file;

    cout << "Имя файла подписи: ";
    cin >> signature;

    if (choice == 1)
        sign(file, signature);

    if (choice == 2)
        verify(file, signature);

    return 0;
}
