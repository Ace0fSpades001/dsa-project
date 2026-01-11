#include <iostream>
#include <string>
#include <algorithm> // for min

using namespace std;

// Constants
const int ALPHABET_SIZE = 26;

// linked list node to store suggestions
struct ListNode {
    string word;
    ListNode* next;
};

// linked list wrapper
struct LinkedList {
    ListNode* head;
    int size;
};

// initialize list
void initList(LinkedList& list) {
    list.head = nullptr;
    list.size = 0;
}

// add word to linked list
void addToList(LinkedList& list, string w) {
    ListNode* newNode = new ListNode;
    newNode->word = w;
    newNode->next = nullptr;
    
    if (list.head == nullptr) {
        list.head = newNode;
    } else {
        ListNode* temp = list.head;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = newNode;
    }
    list.size++;
}

// clear list memory
void clearList(LinkedList& list) {
    ListNode* current = list.head;
    while (current != nullptr) {
        ListNode* temp = current;
        current = current->next;
        delete temp;
    }
    list.head = nullptr;
    list.size = 0;
}

// trie node structure
struct TrieNode {
    TrieNode* children[ALPHABET_SIZE];
    bool isEndOfWord;
};

// create a new trie node
TrieNode* createNode() {
    TrieNode* node = new TrieNode;
    node->isEndOfWord = false;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        node->children[i] = nullptr;
    }
    return node;
}

// insert word into trie
void insertTrie(TrieNode* root, string word) {
    TrieNode* current = root;
    for (char c : word) {
        int index = c - 'a';
        if (index >= 0 && index < ALPHABET_SIZE) {
            if (current->children[index] == nullptr) {
                current->children[index] = createNode();
            }
            current = current->children[index];
        }
    }
    current->isEndOfWord = true;
}

// search for exact word
bool searchTrie(TrieNode* root, string word) {
    TrieNode* current = root;
    for (char c : word) {
        int index = c - 'a';
        if (index < 0 || index >= ALPHABET_SIZE || current->children[index] == nullptr) {
            return false;
        }
        current = current->children[index];
    }
    return (current != nullptr && current->isEndOfWord);
}

// helper to recursively delete nodes
bool deleteHelper(TrieNode* current, string word, int depth) {
    if (!current) return false;

    if (depth == word.size()) {
        if (current->isEndOfWord) {
            current->isEndOfWord = false;
            for (int i = 0; i < ALPHABET_SIZE; i++) if (current->children[i]) return false;
            return true;
        }
        return false;
    }

    int index = word[depth] - 'a';
    if (deleteHelper(current->children[index], word, depth + 1)) {
        delete current->children[index];
        current->children[index] = nullptr;
        if (current->isEndOfWord) return false;
        for (int i = 0; i < ALPHABET_SIZE; i++) if (current->children[i]) return false;
        return true;
    }
    return false;
}

// remove word from trie
void removeTrie(TrieNode* root, string word) {
    deleteHelper(root, word, 0);
}

// helper to collect all words
void collectWords(TrieNode* node, string prefix, LinkedList& list) {
    if (node->isEndOfWord) {
        addToList(list, prefix);
    }
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i]) {
            char c = 'a' + i;
            collectWords(node->children[i], prefix + c, list);
        }
    }
}

// get all words in array
void getAllWords(TrieNode* root, LinkedList& list) {
    clearList(list);
    collectWords(root, "", list);
}

// calculate levenshtein distance
int levenshteinDist(string s1, string s2) {
    int m = s1.length();
    int n = s2.length();
    int dp[51][51]; // assuming max word 50

    for (int i = 0; i <= m; i++) dp[i][0] = i;
    for (int j = 0; j <= n; j++) dp[0][j] = j;

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (s1[i-1] == s2[j-1]) {
                dp[i][j] = dp[i-1][j-1];
            } else {
                dp[i][j] = 1 + min({dp[i-1][j], dp[i][j-1], dp[i-1][j-1]});
            }
        }
    }
    return dp[m][n];
}

// structure for sorting suggestions
struct Match {
    string word;
    int distance;
};

// bubble sort for matches
void sortMatches(Match arr[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j].distance > arr[j+1].distance) {
                Match temp = arr[j];
                arr[j] = arr[j+1];
                arr[j+1] = temp;
            }
        }
    }
}

// main typing mode logic
void startTypingMode(TrieNode* root) {
    cout << "\n=== Smart Typing Mode (Type 'back' to exit) ===\n";
    cin.ignore(); 
    string line;
    while (true) {
        cout << "\n> ";
        getline(cin, line);
        if (line == "back" || line == "exit") break;
        if (line.empty()) continue;

        string finalSentence = "";
        string word = "";
        for (size_t i = 0; i <= line.length(); ++i) {
            if (i < line.length() && line[i] != ' ') {
                word += line[i];
            } else {
                if (word.empty()) continue;
                
                // handle punctuation
                string punct = "";
                while (!word.empty() && ispunct(word.back())) {
                    punct = word.back() + punct;
                    word.pop_back();
                }
                
                string lowerWord = word;
                for(char &c : lowerWord) c = tolower(c);

                if (searchTrie(root, lowerWord)) {
                    finalSentence += word;
                } else {
                    // find suggestions
                    LinkedList all; initList(all);
                    getAllWords(root, all);
                    
                    Match matches[500]; // static buffer
                    int count = 0;
                    ListNode* curr = all.head;
                    while (curr) {
                        matches[count].word = curr->word;
                        matches[count].distance = levenshteinDist(lowerWord, curr->word);
                        curr = curr->next;
                        count++;
                    }
                    sortMatches(matches, count);
                    
                    int k = (count > 3) ? 3 : count;
                    cout << "\nUnknown: '" << word << "'. Suggestions:\n";
                    for(int m=0; m<k; m++) cout << m+1 << ". " << matches[m].word << endl;
                    cout << "0. Keep '"<<word<<"' \nSelect: ";
                    
                    int choice;
                    if (cin >> choice) {
                        if (choice > 0 && choice <= k) {
                            string chosen = matches[choice-1].word;
                            if (isupper(word[0])) chosen[0] = toupper(chosen[0]);
                            finalSentence += chosen;
                        } else {
                            finalSentence += word;
                        }
                    } else {
                        cin.clear(); cin.ignore();
                        finalSentence += word; 
                    }
                    cin.ignore(); // clear buffer after int read
                    clearList(all);
                }
                finalSentence += punct + " ";
                word = "";
            }
        }
        cout << "After Correction: " << finalSentence << endl;
    }
}

// initial dictionary words
string initialWords[] = {
"i","me","you","he","him","she","her","it","we","us","they","them","my","your","his","her","its","our","their","mine","yours","ours","theirs",
"am","is","are","was","were","be","been","being","have","has","had","having","do","does","did","doing","can","could","may","might","must","shall","should","will","would",
"a","an","the","this","that","these","those","each","every","some","any","many","few","all","none",
"of","in","on","at","to","for","with","by","from","up","down","about","into","over","under","before","after","between","among","through","during","without","within","across","behind",
"and","but","or","nor","yet","so","because","although","however","therefore","if","else","then","when","while","where","why","how","whether","than",

"boy","girl","man","woman","male","female","child","children","person","people","human",
"student","teacher","professor","sir","madam","mentor","friend","friends","bestfriend","family",
"parent","father","mother","brother","sister","son","daughter","uncle","aunt","cousin","neighbor",
"boss","manager","classmate","roommate","group","guys","everyone","someone","anyone",

"name","age","years","old","first","second","third","fourth","fifth","final","current","present",

"school","college","university","campus","department","branch","course","degree","subject","class",
"lecture","lesson","lab","practical","theory","exam","test","quiz","mid","final","result","marks",
"grade","attendance","assignment","project","presentation","certificate",
"study","studying","learn","learning","reading","writing","research","revision","notes","book","notebook",

"book","pen","pencil","paper","bag","bottle","phone","mobile","laptop","computer","keyboard","mouse",
"screen","charger","table","chair","room","door","window","home","hostel","house","building","street",
"road","city","town","market","shop","store","inside","outside","here","there","near","far",

"go","going","went","come","coming","came","leave","arrive","start","stop","begin","finish",
"do","doing","did","done","make","making","made","take","taking","took","taken",
"get","getting","got","give","giving","gave","given","see","seeing","saw","seen",
"look","watch","observe","listen","hear","speak","talk","say","tell",
"know","knowing","knew","known","think","thinking","thought","believe","understand",
"remember","forget","want","need","like","love","hate","prefer","enjoy","hope","fear","worry",
"try","trying","work","working","help","helping","buy","sell","pay","spend","save",
"open","close","send","receive","wait","play","eat","drink","sleep","wake","walk","run","sit","stand",

"what","why","when","where","who","whose","which","how","howmuch","howmany",

"today","tomorrow","yesterday","now","then","soon","later","early","late",
"morning","afternoon","evening","night","day","week","month","year","semester",
"always","never","often","sometimes","usually","rarely","frequently",

"good","bad","better","best","worst","big","small","large","tiny","high","low","long","short",
"fast","slow","new","old","young","easy","hard","simple","complex","important","useful","common",
"correct","wrong","true","false",

"happy","sad","angry","excited","tired","sleepy","busy","free","bored","relaxed","stressed",
"healthy","sick","fine","ok","okay","well",

"yes","no","yeah","nope","maybe","sure","right","exactly","probably",

"hello","hi","hey","bye","goodbye","please","thanks","thankyou","sorry","welcome","excuse","pardon",

"office","company","business","job","workplace","employee","employer","meeting","schedule","plan",
"task","deadline","report","email","message","document","discussion","decision","policy","rule","process",

"code","coding","program","programming","developer","software","hardware","data","database",
"algorithm","logic","input","output","system","file","folder","memory","storage","network",
"internet","wifi","online","offline","website","web","application","app","server","client",
"error","bug","issue","fix","update","version","debug","compile","execute","run","build",

"food","water","tea","coffee","breakfast","lunch","dinner","rest","travel","bus","train",

"idea","decision","problem","solution","agree","disagree","guess",
"really","actually","basically","mostly","kind","type","sort","stuff","things"
};




int main() {
    TrieNode* root = createNode();
    for (const string& w : initialWords) insertTrie(root, w);

    int choice;
    do {
        cout << "\n==========================================" << endl;
        cout << "      SMART TYPING ASSISTANT (DSA)        " << endl;
        cout << "==========================================" << endl;
        cout << "1. Start Typing Assistant" << endl;
        cout << "2. Add Word to Dictionary" << endl;
        cout << "3. Delete Word from Dictionary" << endl;
        cout << "4. View All Words" << endl;
        cout << "5. Exit" << endl;
        cout << "Enter choice: ";
        if (!(cin >> choice)) {
            cin.clear(); cin.ignore(); continue;
        }

        string w;
        if (choice == 1) {
            startTypingMode(root);
        } else if (choice == 2) {
            cout << "Add: "; cin >> w; insertTrie(root, w);
        } else if (choice == 3) {
            cout << "Del: "; cin >> w; removeTrie(root, w);
        } else if (choice == 4) {
            LinkedList list; initList(list);
            getAllWords(root, list);
            ListNode* t = list.head;
            while (t) { cout << t->word << endl; t = t->next; }
            clearList(list);
        }
    } while (choice != 5);

    return 0;
}
