#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <windows.h>

using namespace std;

struct Node
{
    unsigned char symbol;
    unsigned long long frequency;
    int left;
    int right;
    bool used;
};

void makeCodes(Node nodes[], int index, string code, string codes[])
{
    if (nodes[index].left == -1 && nodes[index].right == -1)
    {
        codes[nodes[index].symbol] = code;
        return;
    }

    makeCodes(nodes, nodes[index].left, code + "0", codes);
    makeCodes(nodes, nodes[index].right, code + "1", codes);
}

int buildTree(unsigned long long frequency[], Node nodes[], int& count)
{
    count = 0;

    for (int i = 0; i < 256; i++)
    {
        if (frequency[i] > 0)
        {
            nodes[count].symbol = (unsigned char)i;
            nodes[count].frequency = frequency[i];
            nodes[count].left = -1;
            nodes[count].right = -1;
            nodes[count].used = true;
            count++;
        }
    }

    if (count == 0)
        return -1;

    int first = -1;

    while (true)
    {
        int second = -1;

        for (int i = 0; i < count; i++)
        {
            if (nodes[i].used)
            {
                if (first == -1 || nodes[i].frequency < nodes[first].frequency)
                {
                    second = first;
                    first = i;
                }
                else if (second == -1 || nodes[i].frequency < nodes[second].frequency)
                {
                    second = i;
                }
            }
        }

        if (second == -1)
            break;

        nodes[first].used = false;
        nodes[second].used = false;

        nodes[count].frequency = nodes[first].frequency + nodes[second].frequency;
        nodes[count].left = first;
        nodes[count].right = second;
        nodes[count].used = true;

        count++;
    }

    return first; 
}

void compressFile(string inputName, string outputName)
{
    ifstream input(inputName, ios::binary);

    if (!input.is_open())
    {
        cout << "Ошибка открытия файла!\n";
        return;
    }

    vector<unsigned char> data;
    unsigned long long frequency[256] = {};

    char c;

    while (input.get(c))
    {
        unsigned char symbol = (unsigned char)c;
        data.push_back(symbol);
        frequency[symbol]++;
    }

    input.close();

    Node nodes[512];
    int count;

    int root = buildTree(frequency, nodes, count);

    string codes[256];

    if (root != -1)
    {
        if (nodes[root].left == -1)
            codes[nodes[root].symbol] = "0";
        else
            makeCodes(nodes, root, "", codes);
    }

    ofstream output(outputName, ios::binary);

    if (!output.is_open())
    {
        cout << "Ошибка создания файла!\n";
        return;
    }

    // Записываем частоты символов в начало файла
    output.write((char*)frequency, sizeof(frequency));

    unsigned char buffer = 0;
    int bitCount = 0;

    // Записываем закодированные символы
    for (int i = 0; i < data.size(); i++)
    {
        string code = codes[data[i]];

        for (int j = 0; j < code.length(); j++)
        {
            buffer = buffer << 1;

            if (code[j] == '1')
                buffer = buffer | 1;

            bitCount++;

            if (bitCount == 8)
            {
                output.put((char)buffer);
                buffer = 0;
                bitCount = 0;
            }
        }
    }

    // Записываем оставшиеся биты
    if (bitCount > 0)
    {
        buffer = buffer << (8 - bitCount);
        output.put((char)buffer);
    }

    output.close();

    cout << "Файл успешно зашифрован!\n";
}

void decompressFile(string inputName, string outputName)
{
    ifstream input(inputName, ios::binary);

    if (!input.is_open())
    {
        cout << "Ошибка открытия файла!\n";
        return;
    }

    unsigned long long frequency[256] = {};

    // Читаем таблицу частот
    input.read((char*)frequency, sizeof(frequency));

    if (!input)
    {
        cout << "Ошибка чтения файла!\n";
        return;
    }

    Node nodes[512];
    int count;

    int root = buildTree(frequency, nodes, count);

    unsigned long long total = 0;

    for (int i = 0; i < 256; i++)
        total += frequency[i];

    ofstream output(outputName, ios::binary);

    if (!output.is_open())
    {
        cout << "Ошибка создания файла!\n";
        return;
    }

    if (total == 0)
    {
        cout << "Файл успешно расшифрован!\n";
        return;
    }

    // Если в файле только один вид символа
    if (nodes[root].left == -1)
    {
        for (unsigned long long i = 0; i < total; i++)
            output.put((char)nodes[root].symbol);
    }
    else
    {
        unsigned char buffer = 0;
        int bitCount = 0;
        unsigned long long decoded = 0;

        int current = root;

        while (decoded < total)
        {
            // Читаем следующий байт
            if (bitCount == 0)
            {
                char c;

                if (!input.get(c))
                    break;

                buffer = (unsigned char)c;
                bitCount = 8;
            }

            // Получаем один бит
            int bit = (buffer >> (bitCount - 1)) & 1;
            bitCount--;

            if (bit == 0)
                current = nodes[current].left;
            else
                current = nodes[current].right;

            // Если дошли до листа дерева
            if (nodes[current].left == -1 && nodes[current].right == -1)
            {
                output.put((char)nodes[current].symbol);
                decoded++;
                current = root;
            }
        }
    }

    input.close();
    output.close();

    cout << "Файл успешно расшифрован!\n";
}

int main()
{
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    int choice;
    string inputName;
    string outputName;

    while (true)
    {
        cout << "\n===== АЛГОРИТМ ХАФФМЕНА =====\n";
        cout << "1. Зашифровать файл\n";
        cout << "2. Расшифровать файл\n";
        cout << "0. Выход\n";
        cout << "Ваш выбор: ";
        cin >> choice;

        if (choice == 0)
            break;

        if (choice == 1)
        {
            cout << "Введите имя исходного файла: ";
            cin >> inputName;

            cout << "Введите имя нового файла: ";
            cin >> outputName;

            compressFile(inputName, outputName);
        }
        else if (choice == 2)
        {
            cout << "Введите имя зашифрованного файла: ";
            cin >> inputName;

            cout << "Введите имя нового файла: ";
            cin >> outputName;

            decompressFile(inputName, outputName);
        }
        else
        {
            cout << "Неверный выбор!\n";
        }
    }

    return 0;
}
