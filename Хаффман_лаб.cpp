//Алгоритм Хаффмана
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>
#define SIMVOLS 256

typedef struct Huff 
{
    unsigned char ch; //символ-узел, 0-лист
    int chastota; //частота символа
    struct Huff* left; 
    struct Huff* right;  //указатели на потомков
} Huff;

typedef struct 
{
    unsigned char bits[SIMVOLS]; //последовательность битов
    int length; // длина кода
} HuffCode;

int chastota[SIMVOLS] = { 0 }; //таблица из частот символов
HuffCode codes[SIMVOLS]; //таблица для каждого символа из кодов Хаффмана

Huff* create_yzel(unsigned char ch, int chastota, Huff* l, Huff* r) 
{
    Huff* n = (Huff*)malloc(sizeof(Huff));
    n->ch = ch;
    n->chastota = chastota;
    n->left = l;
    n->right = r;
    return n;
}

void destroy_tree(Huff* yzel) 
{
    if (yzel==NULL) return;
    destroy_tree(yzel->left);
    destroy_tree(yzel->right);
    free(yzel);
}

Huff* build_tree() 
{
    Huff* arr[SIMVOLS]; //массив указателей на узлы
    int koll = 0; //количество узлов

    for (int i = 0; i < SIMVOLS; i++) 
    {
        if (chastota[i] > 0)
            arr[koll++] = create_yzel((unsigned char)i, chastota[i], NULL, NULL);
    }

    if (koll == 0) return NULL;

    while (koll > 1) {
        int min1 = 0;
        int min2 = 1;

        if (arr[min2]->chastota < arr[min1]->chastota) {
            int temp = min1;
            min1 = min2;
            min2 = temp;
        }

        for (int i = 2; i < koll; i++) {
            if (arr[i]->chastota < arr[min1]->chastota) {
                min2 = min1;
                min1 = i;
            }
            else if (arr[i]->chastota < arr[min2]->chastota) {
                min2 = i;
            }
        }

        Huff* parent = create_yzel(0, arr[min1]->chastota + arr[min2]->chastota, arr[min1],arr[min2]);

        arr[min1] = parent;
        arr[min2] = arr[koll - 1];
        koll--;
    }

    return arr[0];
}

void generate_codes(Huff* root, unsigned char* path, int depth) 
{
    if (root->left==NULL && root->right==NULL) 
    {
        codes[root->ch].length = depth;
        memcpy(codes[root->ch].bits, path, depth);
        return;
    }

    if (root->left!=NULL) 
    {
        path[depth] = 0;
        generate_codes(root->left, path, depth + 1);
    }

    if (root->right!=NULL) 
    {
        path[depth] = 1;
        generate_codes(root->right, path, depth + 1);
    }
}

void write_chastota(FILE* out) 
{
    fwrite(chastota, sizeof(int), SIMVOLS, out);
}

Huff* read_chastota(FILE* in) 
{
    fread(chastota, sizeof(int), SIMVOLS, in);
    return build_tree();
}

void coding() 
{
    FILE* in = NULL;
    FILE* out = NULL;

    if (fopen_s(&in, "test.txt", "rb") != 0 || fopen_s(&out, "coded.txt", "wb") != 0) {
        printf_s("Ошибка открытия файла\n");
        return;
    }

    write_chastota(out);

    unsigned char buffer = 0;
    int bits = 0;
    int c;

    while ((c = fgetc(in)) != EOF) 
    {
        HuffCode hc = codes[c];
        for (int i = 0; i < hc.length; i++) 
        {
            buffer = buffer << 1;
            if (hc.bits[i]) buffer |= 1;
            bits++;

            if (bits == 8) 
            {
                fputc(buffer, out);
                buffer = 0;
                bits = 0;
            }
        }
    }

    if (bits > 0) 
    {
        buffer = buffer << (8 - bits);
        fputc(buffer, out);
    }

    fclose(in);
    fclose(out);
}

void decoding() 
{
    FILE* in = NULL;
    FILE* out = NULL;

    if (fopen_s(&in, "coded.txt", "rb") != 0 || fopen_s(&out, "decoded.txt", "wb") != 0) 
    
    {
        printf_s("Ошибка открытия файла\n");
        return;
    }

    Huff* root = read_chastota(in);

    int total = 0;
    for (int i = 0; i < SIMVOLS; i++)
    {
        total += chastota[i];
    }

    Huff* cur = root;
    int decoded = 0;
    int byte;

    while ((byte = fgetc(in)) != EOF && decoded < total) 
    {
        for (int i = 7; i >= 0 && decoded < total; i--) 
        {
            int bit = (byte >> i) & 1;

            if (bit == 1)
            {
                cur = cur->right;
            }
            else
            {
                cur = cur->left;
            }
            if (!cur->left && !cur->right) 
            {
                fputc(cur->ch, out);
                decoded++;
                cur = root;
            }
        }
    }

    fclose(in);
    fclose(out);
    destroy_tree(root);
}

int files_equal(const char* a, const char* b) 
{
    FILE* f1 = NULL;
    FILE* f2 = NULL;

    if (fopen_s(&f1, a, "rb") != 0 || fopen_s(&f2, b, "rb") != 0) 
    {
        return 0;
    }

    int x, y;
    while ((x = fgetc(f1)) != EOF && (y = fgetc(f2)) != EOF) 
    {
        if (x != y) 
        {
            fclose(f1); fclose(f2);
            return 0;
        }
    }

    fclose(f1);
    fclose(f2);
    return 1;
}
int main() 
{
    setlocale(LC_ALL, "Rus");

    int rejim;
    printf_s("Выберите режим:\n1 — Кодирование\n2 — Декодирование\n ");
    scanf_s("%d", &rejim);

    if (rejim == 1) 
    {
        FILE* in = NULL;
        if (fopen_s(&in, "test.txt", "rb") != 0)
        {
            printf_s("Файл test.txt не найден\n");
            return 1;
        }


        int c;
        while ((c = fgetc(in)) != EOF) 
        {
            chastota[c]++;
        }
        fclose(in);

        Huff* root = build_tree();
        unsigned char path[SIMVOLS];
        generate_codes(root, path, 0);

        coding();
        destroy_tree(root);

        printf_s("Кодирование завершено\n");
    }
    else if (rejim == 2) 
    {
        decoding();
        printf_s("Декодирование завершено\n");

        if (files_equal("test.txt", "decoded.txt"))
            printf_s("Файлы совпадают\n");
        else
            printf_s("Файлы не совпадают\n");
    }
    else {
        printf_s("Неверный режим\n");
    }

    return 0;
}