#include "util.h"
#include <iostream>
using namespace std;

int clampInt(int val, int minVal, int maxVal)
{
    if(val < minVal){
        return minVal;}
    if(val > maxVal){
        return maxVal;}
    return val;
}

static bool isSpaceChar(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

void trimWhitespace(char *str)
{
    if(str == nullptr){
        return;}

    int len = 0;
    while (str[len] != '\0')
    {
        len++;
    }

    int start = 0;
    while (start < len && isSpaceChar(str[start]))
    {
        start++;
    }

    int end = len - 1;
    while (end >= start && isSpaceChar(str[end]))
    {
        end--;
    }

    int k = 0;
    for (int i = start; i <= end; i++)
    {
        str[k] = str[i];
        k++;
    }
    str[k] = '\0';
}

bool stringEquals(const char *a, const char *b)
{
    if(a == nullptr || b == nullptr){
        return false;}
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0')
    {
        if(a[i] != b[i]){
            return false;}
        i++;
    }
    return a[i] == b[i];
}

void printHeader(const char *title)
{
    cout << "\n===========================================\n";
    cout << " " << title << endl;
    cout << "===========================================\n";
}

void clearScreen()
{
    for (int i = 0; i < 40; i++)
        cout << endl;
}
// belloooo.