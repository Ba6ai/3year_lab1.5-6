#include <windows.h>
#include <iostream>
#include <string>
#include <algorithm>
#include <iomanip>

using namespace std;

// Глобальные переменные
string original_text;
string key; // Ключ (будет перезаписываться при дешифровании)
string encrypted_text;
string decrypted_text;

// Структура для передачи параметров в поток
struct BlockData {
    int start_idx;
    int length;
    bool is_encrypt;
};


// ФУНКЦИЯ ПОТОКА ДЛЯ ОБРАБОТКИ ОДНОГО БЛОКА

DWORD WINAPI ProcessBlock(LPVOID param)
{
    BlockData* data = (BlockData*)param;
    int start = data->start_idx;
    int len = data->length;

    if (data->is_encrypt)
    {
        // Шифрование
        string block = original_text.substr(start, len);
        reverse(block.begin(), block.end());
        for (int i = 0; i < len; ++i) {
            block[i] = block[i] ^ key[i];
        }
        for (int i = 0; i < len; ++i) {
            encrypted_text[start + i] = block[i];
        }
    }
    else
    {
        // Дешифрование
        string block = encrypted_text.substr(start, len);
        for (int i = 0; i < len; ++i) {
            block[i] = block[i] ^ key[i];
        }
        reverse(block.begin(), block.end());
        for (int i = 0; i < len; ++i) {
            decrypted_text[start + i] = block[i];
        }
    }

    return 0;
}

// Вывод в шестнадцатеричном формате
void PrintHex(const string& str) {
    for (unsigned char c : str) {
        cout << hex << uppercase << setw(2) << setfill('0') << (int)c << " ";
    }
    cout << dec << setfill(' ') << "\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");


    //ВВОД ДЛЯ ШИФРОВАНИЯ

    cout << "Введите исходный текст: ";
    getline(cin, original_text);

    cout << "Введите ключ для шифрования: ";
    getline(cin, key);

    int n = original_text.length();
    int k = key.length();

    if (n == 0 || k == 0) {
        cout << "Ошибка: Текст и ключ не могут быть пустыми!\n";
        return 1;
    }

    encrypted_text.resize(n); // Выделяем память под шифр

    // Вычисляем количество блоков
    int num_blocks = (n + k - 1) / k;
    HANDLE* hThreads = new HANDLE[num_blocks];
    BlockData* thread_data = new BlockData[num_blocks];

    for (int i = 0; i < num_blocks; i++)
    {
        thread_data[i].start_idx = i * k;
        thread_data[i].is_encrypt = true;

        // Корректировка длины для последнего блока (если текст не кратен ключу)
        if ((i + 1) * k > n) {
            thread_data[i].length = n - (i * k);
        }
        else {
            thread_data[i].length = k;
        }

        hThreads[i] = CreateThread(
            NULL, 
            0, 
            ProcessBlock, 
            &thread_data[i], 

            0, 
            NULL
        );
    }

    // Ожидаем завершения шифрования
    for (int i = 0; i < num_blocks; i++) {
        WaitForSingleObject(hThreads[i], INFINITE);
        CloseHandle(hThreads[i]);
    }

    cout << "\n--- РЕЗУЛЬТАТ ШИФРОВАНИЯ ---\n";
    cout << "Зашифрованный текст (HEX): \n";
    PrintHex(encrypted_text);

    // Очищаем старые данные потоков, так как при расшифровке длина ключа может быть другой
    delete[] hThreads;
    delete[] thread_data;


    //ВВОД ДЛЯ ДЕШИФРОВАНИЯ


    cout << "Введите ключ для расшифровки: ";
    getline(cin, key);

    int k_dec = key.length();
    if (k_dec == 0) {
        cout << "Ошибка: Ключ не может быть пустым!\n";
        return 1;
    }

    decrypted_text.resize(n); // Выделяем память под расшифрованный текст

    // Пересчитываем количество блоков (на случай, если пользователь ввел ключ другой длины)
    int num_blocks_dec = (n + k_dec - 1) / k_dec;
    hThreads = new HANDLE[num_blocks_dec];
    thread_data = new BlockData[num_blocks_dec];

    for (int i = 0; i < num_blocks_dec; i++)
    {
        thread_data[i].start_idx = i * k_dec;
        thread_data[i].is_encrypt = false; // Флаг дешифрования

        if ((i + 1) * k_dec > n) {
            thread_data[i].length = n - (i * k_dec);
        }
        else {
            thread_data[i].length = k_dec;
        }

        hThreads[i] = CreateThread(NULL, 0, ProcessBlock, &thread_data[i], 0, NULL);
    }

    // Ожидаем завершения дешифрования
    for (int i = 0; i < num_blocks_dec; i++) {
        WaitForSingleObject(hThreads[i], INFINITE);
        CloseHandle(hThreads[i]);
    }

    cout << "\nРЕЗУЛЬТАТ ДЕШИФРОВАНИЯ\n";
    cout << "Расшифрованный текст: " << decrypted_text << "\n";

    if (original_text == decrypted_text) {
        cout << "\n[УСПЕХ] Текст расшифрован верно!\n";
    }
    else {
        cout << "\n[ОШИБКА] Текст не совпадает (введен неверный ключ).\n";
    }

    delete[] hThreads;
    delete[] thread_data;

    return 0;
}