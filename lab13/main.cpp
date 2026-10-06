#include <boost/multiprecision/cpp_int.hpp>
#include <openssl/evp.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using boost::multiprecision::cpp_int;


// Быстрое возведение в степень по модулю:
cpp_int power_mod(cpp_int a, cpp_int e, const cpp_int& n)
{
    cpp_int result = 1;

    a %= n;

    while (e > 0)
    {
        if ((e & 1) != 0)
        {
            result = result * a % n;
        }

        a = a * a % n;
        e >>= 1;
    }

    return result;
}


// НОД двух больших чисел
cpp_int gcd_cpp(cpp_int a, cpp_int b)
{
    while (b != 0)
    {
        cpp_int temp = a % b;

        a = b;
        b = temp;
    }

    return a < 0 ? -a : a;
}


// Расширенный алгоритм Евклида
cpp_int extended_gcd(
    cpp_int a,
    cpp_int b,
    cpp_int& x,
    cpp_int& y)
{
    if (!b)
    {
        x = 1;
        y = 0;

        return a;
    }

    cpp_int x1;
    cpp_int y1;

    cpp_int g = extended_gcd(
        b,
        a % b,
        x1,
        y1
    );

    x = y1;
    y = x1 - (a / b) * y1;

    return g;
}


// Обратное число по модулю:
// a^(-1) mod m
cpp_int modular_inverse(
    cpp_int a,
    const cpp_int& m)
{
    cpp_int x;
    cpp_int y;

    if (extended_gcd(a, m, x, y) != 1)
    {
        throw runtime_error(
            "Обратного элемента не существует"
        );
    }

    x %= m;

    if (x < 0)
    {
        x += m;
    }

    return x;
}

cpp_int random_number(
    unsigned bits,
    mt19937_64& generator)
{
    cpp_int result = 0;

    // Генерируем полные 64-битные блоки
    for (unsigned i = 0; i < bits / 64; ++i)
    {
        result <<= 64;
        result += static_cast<uint64_t>(generator());
    }

    // Оставшиеся биты
    unsigned remainder = bits % 64;

    if (remainder)
    {
        result <<= remainder;

        uint64_t value = generator();

        value &= ((uint64_t(1) << remainder) - 1);

        result += value;
    }

    return result;
}


// Определение длины числа в битах
unsigned bit_length(const cpp_int& number)
{
    unsigned result = 0;

    for (cpp_int temp = number; temp > 0; temp >>= 1)
    {
        ++result;
    }

    return result;
}

// Тест Миллера-Рабина
bool is_probable_prime(
    const cpp_int& number,
    mt19937_64& generator)
{
    const int small_primes[] =
    {
        2, 3, 5, 7, 11, 13,
        17, 19, 23, 29, 31, 37
    };


    if (number < 2)
    {
        return false;
    }


    // Проверяем делимость на маленькие простые числа
    for (int p : small_primes)
    {
        if (number == p)
        {
            return true;
        }

        if (number % p == 0)
        {
            return false;
        }
    }


    // Представляем:
    // number - 1 = d * 2^s

    cpp_int d = number - 1;

    unsigned s = 0;

    while ((d & 1) == 0)
    {
        d >>= 1;
        ++s;
    }


    // Раунды Миллера-Рабина
    for (int i = 0; i < 24; ++i)
    {
        cpp_int a = 2 + random_number(bit_length(number), generator) % (number - 3);

        cpp_int x = power_mod(a, d, number);

        if (x == 1 || x == number - 1)
        {
            continue;
        }

        bool passed = false;

        for (unsigned j = 1; j < s; ++j)
        {
            x = x * x % number;

            if (x == number - 1)
            {
                passed = true;
                break;
            }
        }

        if (!passed)
        {
            return false;
        }
    }

    return true;
}


// Генерация простого числа заданной длины
cpp_int generate_prime(
    unsigned bits,
    mt19937_64& generator)
{
    while (true)
    {
        cpp_int prime = random_number(bits, generator);

        // Число должно быть нечётным
        prime |= 1;

        // Старший бит должен быть установлен,
        // чтобы число действительно имело bits бит
        prime |= cpp_int(1) << (bits - 1);

        if (is_probable_prime(prime, generator))
        {
            return prime;
        }
    }
}

string to_hex(cpp_int number)
{
    if (!number)
    {
        return "0";
    }


    string result;

    const char* digits = "0123456789ABCDEF";

    while (number)
    {
        unsigned digit = static_cast<unsigned>(number & 15);
        result += digits[digit];

        number >>= 4;
    }


    reverse(result.begin(), result.end());

    return result;
}

cpp_int sha3_256(const string& data)
{
    unsigned char digest[64];

    unsigned int digest_length = 0;


    EVP_MD_CTX* context = EVP_MD_CTX_new();

    if (!context)
    {
        throw runtime_error("Ошибка создания EVP_MD_CTX");
    }

    if (EVP_DigestInit_ex(context, EVP_sha3_256(), nullptr) != 1 ||
        EVP_DigestUpdate(context, data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(context, digest, &digest_length) != 1)
    {
        EVP_MD_CTX_free(context);
        throw runtime_error("Ошибка вычисления SHA3-256");
    }


    EVP_MD_CTX_free(context);


    // Перевод массива байтов SHA3 в cpp_int
    cpp_int result = 0;

    for (unsigned i = 0; i < digest_length; ++i)
    {
        result <<= 8;
        result += digest[i];
    }


    return result;
}

// RSA ПАРАМЕТРЫ
struct RSAParams
{
    cpp_int p;
    cpp_int q;

    cpp_int n;
    cpp_int phi;

    cpp_int e;
    cpp_int d;
};

// КЛАСС SERVER
class Server
{
private:

    RSAParams keys;

    mt19937_64& generator;

    // Пользователи, которым уже выдавался бюллетень
    set<string> issued_users;

    // Уже использованные бюллетени
    set<string> spent_ballots;

    // Результаты голосования
    int yes = 0;
    int no = 0;
    int abstain = 0;

public:
    // Конструктор
    Server(mt19937_64& gen) : generator(gen)
    {
        cout << "Генерация RSA 2048 " << "(p,q по 1024 бит)...\n";
        // Открытая экспонента RSA
        keys.e = 65537;

        // Генерируем p и q
        do
        {
            keys.p = generate_prime(1024, generator);
            keys.q = generate_prime(1024, generator);

            // n = p * q
            keys.n = keys.p * keys.q;

            // phi(n)
            keys.phi = (keys.p - 1) * (keys.q - 1);

        }
        while (
            keys.p == keys.q || gcd_cpp(keys.e, keys.phi) != 1
        );

        // d = e^(-1) mod phi(n)
        keys.d = modular_inverse(keys.e, keys.phi);

        cout << "Готово. n = " << bit_length(keys.n) << " бит\n";
    }

    // Получение публичных параметров
    const RSAParams& public_params() const
    {
        return keys;
    }

    // Слепое подписывание
    cpp_int sign_blinded(const string& user_id, const cpp_int& blinded)
    {
        // Проверяем, получал ли пользователь
        // бюллетень раньше
        if (issued_users.count(user_id))
        {
            throw runtime_error("Этот пользователь уже получил бюллетень");
        }

        issued_users.insert(user_id);

        cout << "\nSERVER: получен только blind\n";

        cout << "user = " << user_id << "\n";
        cout << "blind = " << to_hex(blinded) << "\n";

        // Сервер выполняет:
        // blindSignature = blind^d mod n
        cpp_int blind_signature = power_mod(blinded, keys.d, keys.n);

        cout << "blindSignature = " << to_hex(blind_signature) << "\n";

        return blind_signature;
    }

    // Приём бюллетеня
    bool accept_vote(const string& ballot, const cpp_int& signature)
    {
        cout << "\nSERVER: анонимный прием\n userId отсутствует\n";

        // H(m)
        cpp_int hash = sha3_256(ballot);

        // Проверка RSA:
        // signature^e mod n
        cpp_int verified_hash = power_mod(signature, keys.e, keys.n);

        cout << "H(m) = " << to_hex(hash) << "\n";

        cout << "signature^e mod n = " << to_hex(verified_hash) << "\n";

        // Проверяем подпись
        if (hash != verified_hash)
        {
            cout << "ОТКАЗ: неверная подпись\n";
            return false;
        }

        // Для предотвращения повторного
        // использования используем хэш бюллетеня
        string ballot_id = to_hex(hash);

        if (spent_ballots.count(ballot_id))
        {
            cout << "ОТКАЗ: повторное использование бюллетеня\n";
            return false;
        }

        spent_ballots.insert(ballot_id);

        // Определяем вариант ответа
        if (ballot.find("answer=YES") != string::npos)
        {
            ++yes;
        }
        else if (ballot.find("answer=NO") != string::npos)
        {
            ++no;
        }
        else
        {
            ++abstain;
        }

        cout << "ПРИНЯТО\n";

        return true;
    }

    // Вывод результатов
    void show_results() const
    {
        cout << "\n=== РЕЗУЛЬТАТ ===\n";
        cout << "Да: " << yes << "\n";
        cout << "Нет: " << no << "\n";
        cout << "Воздержался: " << abstain << "\n";
    }

    // Отладочный вывод секретных параметров
    void debug()
    {
        cout << "\n=== СЕКРЕТЫ СЕРВЕРА " << "(только для демонстрации) ===\n";
        cout << "p = " << to_hex(keys.p) << "\n";
        cout << "q = " << to_hex(keys.q) << "\n";
        cout << "phi = " << to_hex(keys.phi) << "\n";
        cout << "d = " << to_hex(keys.d) << "\n";
    }
};

class Client
{
private:

    string id;

    string ballot;


    // Клиент получает только публичные параметры
    const RSAParams& keys;

    mt19937_64& generator;


    // Значения протокола
    cpp_int hash;
    cpp_int r;
    cpp_int r_inverse;

    cpp_int blinded;
    cpp_int signature;


public:

    Client(string user_id, const RSAParams& public_keys, mt19937_64& gen) : id(move(user_id)), keys(public_keys),generator(gen) {}

    pair<string, cpp_int> prepare(int answer)
    {
        string answer_code;

        if (answer == 1)
        {
            answer_code = "YES";
        }
        else if (answer == 2)
        {
            answer_code = "NO";
        }
        else
        {
            answer_code = "ABSTAIN";
        }

        // Случайное число,
        // делающее одинаковые голоса различными
        cpp_int nonce = random_number(256, generator);

        // Формируем бюллетень
        ostringstream stream;

        stream
            << "election=2026;"
            << "question=Q1;"
            << "answer="
            << answer_code
            << ";nonce="
            << to_hex(nonce);

        ballot = stream.str();

        // H(m)
        hash = sha3_256(ballot);

        // Генерируем r:
        // gcd(r,n) = 1
        do
        {
            r = random_number(512, generator) % keys.n;
        }
        while (!r || gcd_cpp(r, keys.n) != 1);

        // r^(-1) mod n
        r_inverse = modular_inverse(r, keys.n);

        // Основная формула слепой подписи:
        // blind = H(m) * r^e mod n
        blinded = hash * power_mod(r, keys.e, keys.n) % keys.n;

        cout << "\n=== CLIENT ===\n";
        cout << "Бюллетень:\n" << ballot << "\n";
        cout << "H(m) = " << to_hex(hash) << "\n";
        cout << "r = " << to_hex(r) << "\n";
        cout << "r^(-1) mod n = " << to_hex(r_inverse) << "\n";
        cout << "blind = " << to_hex(blinded) << "\n";
        
        return {ballot, blinded};
    }

    // Снятие маски
    cpp_int unblind(const cpp_int& blind_signature)
    {
        // signature = и blindSignature * r^(-1) mod n
        signature = blind_signature * r_inverse % keys.n;
        cout << "\nCLIENT:\n" << "signature = " << "blindSignature * " << "r^(-1) mod n\n";
        cout << "signature = " << to_hex(signature) << "\n";
        return signature;
    }
};

int main()
{
    try
    {
        mt19937_64 generator(static_cast<uint64_t>(chrono::high_resolution_clock::now().time_since_epoch().count()));
        cout << " АНОНИМНОЕ ГОЛОСОВАНИЕ / СЛЕПАЯ RSA-ПОДПИСЬ\n";

        Server server(generator);


        // Публичные параметры RSA
        cout << "\n=== PUBLIC ===\n";
        cout << "e = " << server.public_params().e << "\n";
        cout << "n = " << to_hex(server.public_params().n) << "\n";

        // Секретные параметры
        server.debug();

        int answer;

        cout << "\n1 - Да\n" << "2 - Нет\n" << "3 - Воздержался\n" << "\nВыбор: ";
        cin >> answer;

        if (!cin || answer < 1 || answer > 3)
        {
            throw runtime_error("Некорректный вариант ответа");
        }

        string user_id;
        cout << "ID участника: ";
        cin >> user_id;

        RSAParams public_keys;

        public_keys.n = server.public_params().n;
        public_keys.e = server.public_params().e;
        Client client(user_id, public_keys, generator);

        // Клиент формирует и ослепляет бюллетень
        auto [message, blinded] = client.prepare(answer);

        cout << "\nCLIENT -> SERVER: blind\n";

        // Сервер подписывает ослеплённый бюллетень
        cpp_int blind_signature = server.sign_blinded(user_id, blinded);

        cout << "\nSERVER -> CLIENT: " << "blindSignature\n";

        // Клиент снимает маску
        cpp_int signature = client.unblind(blind_signature);

        // Передача бюллетеня по анонимному каналу
        cout << "\nCLIENT -> SERVER " << "(анонимно): " << "ballot + signature\n";

        server.accept_vote(message, signature);

        // Проверка защиты от повторного голосования
        int repeat;

        cout << "\nПовторить тот же бюллетень? 1/0: ";
        cin >> repeat;

        if (repeat)
        {
            server.accept_vote(message, signature);
        }

        // Итоговые результаты
        server.show_results();
    }
    catch (const exception& error)
    {
        cerr << "ERROR: " << error.what() << "\n";
        return 1;
    }

    return 0;
}