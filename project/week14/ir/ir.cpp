#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <cctype>
#include <algorithm>
#include <stdexcept>
using namespace std;

enum VectorType { COUNT = 1, BINARY, SMOOTHING_TF, TF_IDF };

vector<string> tokenize(string text, bool lowercase) {
    if (lowercase) {
        for (char& c : text)
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }

    istringstream input(text);
    vector<string> words;
    string word;
    while (input >> word)
        words.push_back(word);

    return words;
}

class Document {
public:
    string filename;
    vector<string> words;
    vector<double> tfVector;
    double similarity;

    Document(string filename) : filename(filename), similarity(0.0) {}

    void load(bool lowercase) {
        ifstream file(filename);
        if (!file)
            throw runtime_error("파일을 열 수 없습니다: " + filename);

        string text;
        string line;
        while (getline(file, line))
            text += line + " ";

        words = tokenize(text, lowercase);
    }
};

int findWord(const vector<string>& vocabulary, const string& word) {
    for (size_t i = 0; i < vocabulary.size(); i++) {
        if (vocabulary[i] == word)
            return static_cast<int>(i);
    }
    return -1;
}

vector<string> buildVocabulary(const vector<Document>& documents) {
    vector<string> vocabulary;
    for (const Document& doc : documents) {
        for (const string& word : doc.words) {
            if (findWord(vocabulary, word) == -1)
                vocabulary.push_back(word);
        }
    }
    return vocabulary;
}

vector<double> makeTFVector(const vector<string>& words, const vector<string>& vocabulary) {
    vector<double> tf(vocabulary.size(), 0.0);
    for (const string& word : words) {
        int index = findWord(vocabulary, word);
        if (index != -1)
            tf[index]++;
    }
    return tf;
}

vector<double> makeIDFVector(const vector<Document>& documents, const vector<string>& vocabulary) {
    vector<double> idf(vocabulary.size(), 0.0);
    for (size_t i = 0; i < vocabulary.size(); i++) {
        int df = 0;
        for (const Document& doc : documents) {
            // 한 문서에 같은 단어가 여러 번 나와도 df는 1만 증가
            if (findWord(doc.words, vocabulary[i]) != -1)
                df++;
        }
        // vocabulary는 문서에서 만든 목록이므로 각 단어의 df는 1 이상
        idf[i] = log10(static_cast<double>(documents.size()) / df);
    }
    return idf;
}

vector<double> makeVector(const vector<string>& words, const vector<string>& vocabulary,
                          VectorType type, const vector<double>& idf) {
    vector<double> values = makeTFVector(words, vocabulary);
    if (type == COUNT || words.empty())
        return values;

    for (size_t i = 0; i < values.size(); i++) {
        if (type == BINARY) {
            values[i] = (values[i] > 0) ? 1.0 : 0.0;
        } else {
            values[i] /= words.size();
            if (type == TF_IDF)
                values[i] *= idf[i];
        }
    }
    return values;
}

double cosineSimilarity(const vector<double>& a, const vector<double>& b) {
    double dot = 0.0;
    double normA = 0.0;
    double normB = 0.0;

    for (size_t i = 0; i < a.size(); i++) {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }
    if (normA == 0 || normB == 0)
        return 0.0;

    return dot / (sqrt(normA) * sqrt(normB));
}

void printVector(const vector<double>& v) {
    cout << "[ ";
    for (double value : v)
        cout << value << " ";
    cout << "]" << endl;
}

int readChoice(int maxChoice) {
    string line;
    while (true) {
        cout << "선택: ";
        if (!getline(cin, line))
            throw runtime_error("메뉴 입력이 종료되었습니다.");

        istringstream input(line);
        int choice;
        char extra;
        if (input >> choice && !(input >> extra) && choice >= 1 && choice <= maxChoice)
            return choice;

        cout << "1부터 " << maxChoice << " 사이의 번호를 입력하세요." << endl;
    }
}

int main() {
    try {
        cout << "벡터 표현 방식을 선택하세요." << endl;
        cout << "1. Count Vector" << endl;
        cout << "2. Binary Vector" << endl;
        cout << "3. Smoothing TF Vector" << endl;
        cout << "4. TF-IDF Vector" << endl;
        VectorType type = static_cast<VectorType>(readChoice(4));

        cout << "\n문서와 검색어의 전처리 방식을 선택하세요." << endl;
        cout << "1. 원문 그대로 (대소문자 구분)" << endl;
        cout << "2. 전체 소문자로 변환" << endl;
        bool lowercase = (readChoice(2) == 2);

        vector<Document> documents;
        documents.push_back(Document("doc1.txt"));
        documents.push_back(Document("doc2.txt"));
        documents.push_back(Document("doc3.txt"));
        documents.push_back(Document("doc4.txt"));

        for (Document& doc : documents)
            doc.load(lowercase);

        vector<string> vocabulary = buildVocabulary(documents);
        cout << "\nVocabulary" << endl;
        cout << "[ ";
        for (const string& word : vocabulary)
            cout << word << " ";
        cout << "]" << endl;

        vector<double> idf;
        if (type == TF_IDF)
            idf = makeIDFVector(documents, vocabulary);

        cout << "\nDocument Vectors" << endl;
        for (Document& doc : documents) {
            doc.tfVector = makeVector(doc.words, vocabulary, type, idf);
            cout << doc.filename << " ";
            printVector(doc.tfVector);
        }

        cout << "\n검색어를 입력하세요: ";
        string query;
        if (!getline(cin, query))
            throw runtime_error("검색어 입력이 종료되었습니다.");

        vector<string> queryWords = tokenize(query, lowercase);
        vector<double> queryVector = makeVector(queryWords, vocabulary, type, idf);
        cout << "Query Vector ";
        printVector(queryVector);

        for (Document& doc : documents)
            doc.similarity = cosineSimilarity(queryVector, doc.tfVector);

        stable_sort(documents.begin(), documents.end(), [](const Document& a, const Document& b) {
            return a.similarity > b.similarity;
        });

        cout << "\nSearch Result" << endl;
        for (const Document& doc : documents)
            cout << doc.filename << " : " << doc.similarity << endl;

        if (documents.front().similarity > 0) {
            cout << "\n가장 유사한 문서: " << documents.front().filename << endl;
            cout << "유사도: " << documents.front().similarity << endl;
        } else {
            cout << "\n모든 문서의 유사도가 0입니다." << endl;
        }
    }
    catch (const exception& e) {
        cerr << "오류: " << e.what() << endl;
        return 1;
    }
    return 0;
}
