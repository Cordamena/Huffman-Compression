#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <bitset>
using namespace std;
class Node{
    unsigned int key;
    int freq;
    Node *left, *right;
    public:
    Node(unsigned int k=0, int f=0, Node* l=nullptr, Node* r=nullptr){
        key=k;
        freq=f;
        left=l;
        right=r;
    }
    static bool huffTreeSort(const Node* el1, const Node* el2){
        return (el1->freq < el2->freq);
    }
    unsigned int getKey() const{return key;}
    Node* getLeft() const {return left;}
    Node* getRight() const {return right;}
    bool isLeaf() const {return left==nullptr && right==nullptr;}
    friend void encode(ifstream &, ofstream &);
};
void buildHuffmanCodes(Node* node, const string& path, map<unsigned int, string>& huffmanCodes){ // Функция для рекурсивного обхода дерева и построения кодов Хаффмана
    if (node == nullptr) {
        return;
    }
    if (node->isLeaf()) {
        huffmanCodes[node->getKey()] = path;
        return;
    }
    if (node->getLeft() != nullptr) {
        buildHuffmanCodes(node->getLeft(), path + "0", huffmanCodes);
    }
    if (node->getRight() != nullptr) {
        buildHuffmanCodes(node->getRight(), path + "1", huffmanCodes);
    }
}
void deleteTree(Node* node){
    if (node == nullptr){
        return;
    }
    deleteTree(node->getLeft());
    deleteTree(node->getRight());
    delete node;
}
unsigned int readSymbol(ifstream &in, char &symbol){ // запись UTF-8 символа в виде вектора (типа unsigned int)
    unsigned char first_byte=(unsigned char)symbol; 
    unsigned int result=first_byte;
    if (first_byte<128) return result;
    else if (first_byte>=192 && first_byte<224) {
        in.get(symbol);
        unsigned char second_byte=(unsigned char)symbol;
        result=(result<<8)|second_byte;
        return result;
    }
    else if (first_byte>=224 && first_byte<240) {
        for (int i=0; i<2; i++) {
            in.get(symbol);
            unsigned char next_byte=(unsigned char)symbol;
            result=(result<<8)|next_byte;
        }
        return result;
    }
    else if (first_byte>=240) {
        for (int i=0; i<3; i++) {
            in.get(symbol);
            unsigned char next_byte=(unsigned char)symbol;
            result=(result<<8)|next_byte;
        }
        return result;
    }
    return result;
}
void writeSymbol(unsigned int key, ofstream &out){ // выписывает в файл 1 UTF-8 символ
    if (key>0xFFFFFF){  // 4 байта
        for (int j=24; j>=0; j-=8){
            out.put((unsigned char)(key>>j));
        }
    }
    else if (key>0xFFFF) {  // 3 байта
        for (int j=16; j>=0; j-=8){
            out.put((unsigned char)(key>>j));
        }
    }
    else if (key > 0xFF) {  // 2 байта
        for (int j=8; j>=0; j-=8){
            out.put((unsigned char)(key>>j));
        }
    }
    else{  // 1 байт
        out.put((unsigned char)key);
    }
}
void convertAndWriteCode(string code, ofstream& out){ // записыват длину символа и код символа в двоичном виде
    int strLength=code.length();
    for (int j=24; j>=0; j-=8){ // записываем длину кодового слова (тип int) в 4 байта
        out.put((unsigned char)((unsigned int)strLength>>j));
    }
    char byteLength=0;
    unsigned char byte=0;
    for (int i=0; i<strLength; i++){
        if (code[i]=='1'){
            byte=byte<<1;
            byte|=1;
            byteLength++;
        }
        else{
            byte=byte<<1;
            byteLength++;
        }
        if (byteLength==8){
            out.put(byte);
            byte=0;
            byteLength=0;
        }
    }
    if (byteLength){
        byte=byte<<(8-byteLength);
        out.put(byte);
    }
}
void write8Bits(string str, ofstream& out){ // запись 8 символов ('0' и '1') в виде байтового вектора
    unsigned char byte=0;
    if (str.length()>8){
        cout<<"Error: write8Bits function was used incorrectly";
        exit(1);
    }
    for (int i=0; i<8; i++){
        if (str[i]=='1'){
            byte=byte<<1;
            byte|=1;
        }
        else{
            byte=byte<<1;
        }
    }
    out.put(byte);
}
void encode(ifstream & in, ofstream & out){
    if (in.peek()==EOF){
        cout<<"The file is empty."<<endl;
        exit(1);
    }
    bool flag;
    char symbol;
    unsigned int utf8symbol;
    vector<Node*> huffmanTree;
    
    in.get(symbol);
    utf8symbol=readSymbol(in, symbol);
    huffmanTree.push_back(new Node(utf8symbol, 1));
    while (in.get(symbol)){
        utf8symbol=readSymbol(in, symbol);
        flag=false;
        for (int i=0; i<huffmanTree.size(); i++){
            if(utf8symbol==huffmanTree[i]->key){
                huffmanTree[i]->freq++;
                flag=true;
                break;
            }
        }
        if(!flag){
            huffmanTree.push_back(new Node(utf8symbol, 1));
        }
    }
    int size=huffmanTree.size();
    sort(huffmanTree.begin(), huffmanTree.end(), Node::huffTreeSort);

    while(huffmanTree.size()>1){ // Строим дерево хаффмана
        int freqSum=huffmanTree[0]->freq+huffmanTree[1]->freq;
        huffmanTree.push_back(new Node(0, freqSum, huffmanTree[0], huffmanTree[1]));
        huffmanTree.erase(huffmanTree.begin(), huffmanTree.begin()+2);
        sort(huffmanTree.begin(), huffmanTree.end(), Node::huffTreeSort);
    }

    Node* root=huffmanTree[0]; // строим множество пар символы и их кодовых символов
    map<unsigned int, string> huffmanCodes;
    buildHuffmanCodes(root,"", huffmanCodes);
    deleteTree(root);
    huffmanTree.clear();

    for (int j=24; j>=0; j-=8){ // записывем кол-во различных символов
        out.put((unsigned char)((unsigned int)size>>j));
    }
    for (const auto pair: huffmanCodes){
        const unsigned int& symbol=pair.first;
        const string& code = pair.second;
        writeSymbol(symbol, out);
        convertAndWriteCode(code, out);
    }

    in.close();
    in.open("text.txt", ios::in);

    string result="";
    while (in.get(symbol)){
        utf8symbol=readSymbol(in, symbol);
        result+=huffmanCodes[utf8symbol];
        while (result.length()>=8){
            string subStr=result.substr(0, 8);
            result.erase(0, 8);
            write8Bits(subStr, out);
        }
    }
    if (result.length()!=0){
        unsigned char byte=0;
        for (int i=0; i<result.length(); i++){
            if (result[i]=='1'){
                byte=byte<<1;
                byte|=1;
            }
            else{
                byte=byte<<1;
            }
        }
        byte=byte<<(8-result.length());
        out.put(byte);
    }
    in.close();
    out.close();
}
unsigned int read32Bits(ifstream& in){ // считывает 4 байта для переменных типа unsigned int
    unsigned int intvec=0;
    char symbol;
    for (int i=0; i<4; i++){
        in.get(symbol);
        intvec=intvec<<8;
        intvec|=(unsigned char)symbol;
    }
    return intvec;
}
string binCodeToString(ifstream& in, int sizeOfcode){ // конвертирует коды, записанные в бинарной форме, в строку из 0 и 1
    int amountOfFullBytes=sizeOfcode/8;
    int amountOfRemainingBits=sizeOfcode%8;
    string result="";
    for (int i=0; i<amountOfFullBytes; i++){
        char temp;
        unsigned char byte;
        in.get(temp);
        byte=(unsigned char)temp;
        for (int i=7; i>=0;i--){
            if(((byte>>i)&1)==1)result+="1";
            else result+="0";
        }
    }
    if (amountOfRemainingBits!=0){
        int maxShift=7;
        char temp;
        unsigned char byte;
        in.get(temp);
        byte=(unsigned char)temp;
        for (int i=0; i<amountOfRemainingBits; i++){
            if(((byte>>maxShift)&1)==1)result+="1";
            else result+="0";
            maxShift--;
        }
    }
    return result;
}
bool codesSort(const pair<unsigned int, string> & el1, const pair<unsigned int, string> & el2){
    return el1.second.length() < el2.second.length();
}
void decode(ifstream & in, ofstream & out){
    if (in.peek()==EOF){
        cout<<"The file is empty."<<endl;
        exit(1);
    }
    int size=read32Bits(in); // считываем кол-во различных символов
    unsigned int utf8symbol;
    char symbol;
    vector<pair<unsigned int, string>> Codes; // для хранения кодов 
    for (int i=0; i<size; i++){
        in.get(symbol);
        utf8symbol=readSymbol(in, symbol);
        int sizeOfcode=read32Bits(in);
        string code=binCodeToString(in, sizeOfcode);
        Codes.push_back(pair<unsigned int, string>(utf8symbol, code));
    }
    sort(Codes.begin(), Codes.end(), codesSort);
    string result="";
    while (in.get(symbol)){ // дикодирование сообщения
        unsigned char byte=(unsigned char)symbol;
        for (int i=7; i>=0; i--){ // побитово формируем строку
            if(((byte>>i)&1)==1)result+="1";
            else result+="0";
            for (int j=0; j<Codes.size(); j++){ // если получившаяся строка соответсвует какому-то кодовому слову из таблицы, то бы удаляем это кодовое слово из строки и записываем в файл соответствующий символ
                if(result==Codes[j].second){
                    writeSymbol(Codes[j].first, out);
                    result.erase(0, Codes[j].second.length());
                    break;
                }
            }
        }
    }
    in.close();
    out.close();
}

int main(){
    bool flag=true;
    bool flag_mode;
    cout<<"Do you wish to encode or to decode? [e/d]"<<endl;
    while (flag){
        unsigned char input;
        cin>>input;
        if (input=='e'){
            flag_mode=true;
            flag=false;
        }
        else if (input=='d'){
            flag_mode=false;
            flag=false;
        }
        else{
            cout<<"Invalid input, please try again. [e/d]"<<endl;
        }
    }
    if (flag_mode){
        ifstream ein("text.txt", ios::in);
        ofstream eout("encoded.bin", ios::out | ios::binary);
        if (!ein.is_open() || !eout.is_open()){
            cout << "Error: Failed to open a file/files." << endl;
            exit(1);
        }
        encode(ein, eout);
        cout<<"Encoding complete! The result is saved in 'encoded.bin'"<<endl;
    }
    else{
        ifstream din("encoded.bin", ios::binary);
        ofstream dout("decoded.txt", ios::binary);
        if (!din.is_open() || !dout.is_open()){
            cout << "Error: failed to open a file/files." << endl;
            exit(1);
        }
        decode(din, dout);
        cout<<"Decoding complete! The result is saved in 'decoded.txt'"<<endl;
    }
}