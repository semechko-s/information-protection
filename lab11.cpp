#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <cstdint>
#include <openssl/sha.h>

using namespace std;

// g++ -Wall -Wextra -Wno-deprecated-declarations lab11.cpp -o dsa -lcrypto
// возведение в степень по модулю:
long long power(long long a, long long b, long long m)
{
    long long result = 1;

    a %= m;

    while (b > 0)
    {
        if (b & 1)
            result = result * a % m;

        a = a * a % m;
        b >>= 1;
    }

    return result;
}

// Расширенный алгоритм Евклида
long long extendedGCD(long long a, long long b, long long& x, long long& y)
{
    if (b == 0)
    {
        x = 1;
        y = 0;
        return a;
    }

    long long x1, y1;

    long long gcd = extendedGCD(b, a % b, x1, y1);

    x = y1;
    y = x1 - (a / b) * y1;

    return gcd;
}

// Обратный элемент:
long long inverse(long long a, long long m)
{
    long long x, y;

    long long gcd = extendedGCD(a, m, x, y);

    if (gcd != 1)
        return -1;

    x %= m;

    if (x < 0)
        x += m;

    return x;
}

vector<unsigned char> hashFile(const string& fileName)
{
    ifstream file(fileName, ios::binary);

    if (!file)
    {
        cout << "Не удалось открыть файл\n";
        return {};
    }

    SHA256_CTX ctx;

    SHA256_Init(&ctx);

    char buffer[4096];

    while (file.read(buffer, sizeof(buffer)))
    {
        SHA256_Update(&ctx, buffer, sizeof(buffer));
    }

    if (file.gcount() > 0)
    {
        SHA256_Update(
            &ctx,
            buffer,
            file.gcount()
        );
    }

    unsigned char hash[SHA256_DIGEST_LENGTH];

    SHA256_Final(hash, &ctx);

    return vector<unsigned char>(hash, hash + SHA256_DIGEST_LENGTH);
}

// Преобразование SHA-256 в число по модулю q
long long getHash(const vector<unsigned char>& hash, long long q)
{
    long long h = 0;

    for (unsigned char byte : hash)
    {
        h = (h * 256 + byte) % q;
    }

    return h;
}


// Параметры DSA
struct DSAParameters
{
    long long p = 467;
    long long q = 233;
    long long g = 4;
};


// Ключи DSA
struct DSAKeys
{
    long long x; // закрытый
    long long y; // открытый
};

// Генерация ключей
DSAKeys generateKeys(const DSAParameters& params)
{
    random_device rd;
    mt19937_64 gen(rd());

    // x принадлежит [1, q-1]
    long long x =
        1 + gen() % (params.q - 1);

    // y = g^x mod p
    long long y =
        power(params.g, x, params.p);

    return {x, y};
}

// Сохранение закрытого ключа
bool savePrivateKey(long long x, const string& fileName)
{
    ofstream out(fileName);

    if (!out)
        return false;

    out << x << '\n';

    return true;
}

// Сохранение открытого ключа
bool savePublicKey(long long y, const string& fileName)
{
    ofstream out(fileName);

    if (!out)
        return false;

    out << y << '\n';

    return true;
}

// Загрузка закрытого ключа
bool loadPrivateKey(long long& x, const string& fileName)
{
    ifstream in(fileName);

    if (!in)
        return false;

    in >> x;

    return !in.fail();
}

// Загрузка открытого ключа
bool loadPublicKey(long long& y, const string& fileName)
{
    ifstream in(fileName);

    if (!in)
        return false;

    in >> y;

    return !in.fail();
}

// Подписание файла
// r = (g^k mod p) mod q
// s = k^(-1) * (H(m) + x*r) mod q
bool signFile(const string& fileName, const string& signatureFile, long long x, const DSAParameters& params)
{
    vector<unsigned char> hash = hashFile(fileName);

    if (hash.empty())
        return false;

    long long h = getHash(hash, params.q);

    random_device rd;
    mt19937_64 gen(rd());

    long long r;
    long long s;

    // k должен быть в диапазоне 1 ... q-1.
    // Кроме того, r и s не должны быть равны 0.
    do
    {
        long long k = 1 + gen() % (params.q - 1);

        // r = (g^k mod p) mod q
        r = power(params.g, k, params.p) % params.q;

        if (r == 0)
            continue;

        // k^(-1) mod q
        long long kInv = inverse(k, params.q);

        if (kInv == -1)
            continue;

        // s = k^(-1) * (h + x*r) mod q
        s = kInv * ((h + x * r) % params.q) % params.q;

    }
    while (r == 0 || s == 0);

    ofstream out(signatureFile);

    if (!out)
    {
        cout << "Не удалось создать файл подписи\n";
        return false;
    }

    out << r << ' ' << s << '\n';

    return true;
}

// Проверка подписи
// w  = s^(-1) mod q
// u1 = h*w mod q
// u2 = r*w mod q
// v  = ((g^u1 * y^u2) mod p) mod q
// Подпись верна, если v == r

bool verifyFile(const string& fileName, const string& signatureFile, long long y, const DSAParameters& params)
{
    vector<unsigned char> hash = hashFile(fileName);

    if (hash.empty())
        return false;

    long long h = getHash(hash, params.q);

    ifstream in(signatureFile);

    if (!in)
    {
        cout << "Не удалось открыть файл подписи\n";
        return false;
    }

    long long r, s;

    in >> r >> s;

    if (in.fail())
    {
        cout << "Некорректный файл подписи\n";
        return false;
    }

    // Проверяем диапазон r и s.
    if (r <= 0 || r >= params.q || s <= 0 || s >= params.q)
    {
        cout << "Подпись имеет некорректные параметры\n";
        return false;
    }

    // w = s^(-1) mod q
    long long w = inverse(s, params.q);

    if (w == -1)
        return false;

    // u1 = h*w mod q
    long long u1 = h * w % params.q;

    // u2 = r*w mod q
    long long u2 = r * w % params.q;

    // g^u1 mod p
    long long part1 = power(params.g, u1, params.p);

    // y^u2 mod p
    long long part2 = power(y, u2, params.p);

    // v = ((g^u1 * y^u2) mod p) mod q
    long long v = (part1 * part2) % params.p;

    v %= params.q;

    return v == r;
}

// Генерация ключей
void generateKeyPair()
{
    DSAParameters params;

    DSAKeys keys = generateKeys(params);

    if (!savePrivateKey(keys.x, "private.key"))
    {
        cout << "Не удалось сохранить закрытый ключ\n";
        return;
    }

    if (!savePublicKey(keys.y, "public.key"))
    {
        cout << "Не удалось сохранить открытый ключ\n";
        return;
    }

    cout << "\nКлючи успешно созданы.\n";

    cout << "Закрытый ключ: private.key\n";
    cout << "Открытый ключ: public.key\n";

    cout << "\nПараметры DSA:\n";
    cout << "p = " << params.p << '\n';
    cout << "q = " << params.q << '\n';
    cout << "g = " << params.g << '\n';

    cout << "\nЗакрытый ключ x = " << keys.x << '\n';

    cout << "Открытый ключ y = " << keys.y << '\n';
}

// Подписание
void sign()
{
    string fileName;
    string signatureName;

    cout << "Имя файла: ";
    cin >> fileName;

    cout << "Файл подписи: ";
    cin >> signatureName;

    long long x;

    if (!loadPrivateKey(x, "private.key"))
    {
        cout << "Не удалось загрузить private.key\n";
        return;
    }

    DSAParameters params;

    if (signFile(fileName, signatureName, x, params))
    {
        cout << "Файл успешно подписан.\n";
    }
}

// Проверка
void verify()
{
    string fileName;
    string signatureName;

    cout << "Имя файла: ";
    cin >> fileName;

    cout << "Файл подписи: ";
    cin >> signatureName;

    long long y;

    if (!loadPublicKey(y, "public.key"))
    {
        cout << "Не удалось загрузить public.key\n";
        return;
    }

    DSAParameters params;

    if (verifyFile(fileName, signatureName, y, params))
    {
        cout << "\nПодпись ВЕРНА.\n";
        cout << "Файл не был изменен.\n";
    }
    else
    {
        cout << "\nПодпись НЕВЕРНА.\n";
        cout << "Файл был изменен или подпись не соответствует файлу.\n";
    }
}

int main()
{
    int choice;
    cout << "DSA / FIPS 186\n";
    cout << "1 - Сгенерировать ключи\n";
    cout << "2 - Подписать файл\n";
    cout << "3 - Проверить подпись\n";
    cout << "0 - Выход\n\n";

    cout << "Выберите действие: ";
    cin >> choice;

    switch (choice)
    {
        case 1:
            generateKeyPair();
            break;

        case 2:
            sign();
            break;

        case 3:
            verify();
            break;

        case 0:
            return 0;

        default:
            cout << "Неверный выбор.\n";
    }

    return 0;
}