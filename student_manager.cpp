/*
================================================================================
  STUDENT MANAGEMENT SYSTEM
  Data Structures & Algorithms Project

  Fixed I/O handling so menus/prompts show correctly in Code::Blocks.
================================================================================
*/

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <queue>
#include <stack>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <cstdlib>
#include <sstream>

using namespace std;

struct GradeAction { string course; bool existed; double prev; };

struct Student {
    int id;
    string name;
    map<string,double> grades;
    set<string> courses;
    map<string,pair<int,int>> attendance;
    double gpa = 0.0;
    stack<GradeAction> gradeUndo;
};

struct Course {
    string code;
    string name;
    int capacity = 0;
    set<string> prereqs;
    set<int> enrolled;
    queue<int> waitlist;
    set<int> waitset;
};

class StudentBST {
    struct Node { int id; Node* left; Node* right; Node(int v):id(v),left(nullptr),right(nullptr){} };
    Node* root = nullptr;
    Node* insertRec(Node* n, int id, bool& ins){ if(!n){ins=true; return new Node(id);} if(id<n->id) n->left=insertRec(n->left,id,ins); else if(id>n->id) n->right=insertRec(n->right,id,ins); else ins=false; return n; }
    Node* searchRec(Node* n, int id) const { if(!n) return nullptr; if(id==n->id) return n; if(id<n->id) return searchRec(n->left,id); return searchRec(n->right,id);}
    Node* minNode(Node* n){ while(n&&n->left) n=n->left; return n; }
    Node* deleteRec(Node* n, int id, bool& rem){ if(!n) return nullptr; if(id<n->id) n->left=deleteRec(n->left,id,rem); else if(id>n->id) n->right=deleteRec(n->right,id,rem); else { rem=true; if(!n->left){ Node* r=n->right; delete n; return r; } if(!n->right){ Node* l=n->left; delete n; return l; } Node* s=minNode(n->right); n->id=s->id; n->right=deleteRec(n->right,s->id,rem);} return n; }
    void inorderRec(Node* n, vector<int>& out) const { if(!n) return; inorderRec(n->left,out); out.push_back(n->id); inorderRec(n->right,out);}
    void destroy(Node* n){ if(!n) return; destroy(n->left); destroy(n->right); delete n; }
public:
    ~StudentBST(){ destroy(root);}
    bool insert(int id){ bool ins=false; root=insertRec(root,id,ins); return ins; }
    bool contains(int id) const { return searchRec(root,id)!=nullptr; }
    bool remove(int id){ bool rem=false; root=deleteRec(root,id,rem); return rem; }
    vector<int> inorder() const { vector<int> v; inorderRec(root,v); return v; }
};

class StudentManager {
    StudentBST bst;
    map<int,Student> students;
    int nextId = 1;
public:
    bool addStudent(int id, const string& name){ if(students.count(id)) return false; if(!bst.insert(id)) return false; Student s; s.id=id; s.name=name; students[id]=s; return true; }
    bool removeStudent(int id){ if(!students.count(id)) return false; if(!bst.remove(id)) return false; students.erase(id); return true; }
    Student* get(int id){ auto it=students.find(id); if(it==students.end()) return nullptr; return &it->second; }
    vector<Student*> listById(){ vector<Student*> r; for(int id: bst.inorder()) r.push_back(&students[id]); return r; }
    map<int,Student>& ref(){ return students; }
    int addStudentAuto(const string& name){
        int id = nextId;
        while(students.count(id)) ++id;
        Student s; s.id=id; s.name=name; students[id]=s; bst.insert(id);
        nextId = id + 1;
        return id;
    }
};

class CourseManager {
    map<string,Course> courses;
public:
    bool addCourse(const string& code, const string& name, int cap){ if(courses.count(code)) return false; Course c; c.code=code; c.name=name; c.capacity=cap; courses[code]=c; return true; }
    bool setCapacity(const string& code, int cap){ auto it=courses.find(code); if(it==courses.end()) return false; it->second.capacity=cap; return true; }
    bool addPrereq(const string& code, const string& pre){ auto it=courses.find(code); if(it==courses.end()) return false; if(!courses.count(pre)) return false; it->second.prereqs.insert(pre); return true; }
    Course* get(const string& code){ auto it=courses.find(code); if(it==courses.end()) return nullptr; return &it->second; }
    vector<Course*> all(){ vector<Course*> v; for(auto& p: courses) v.push_back(&p.second); return v; }
};

class EnrollmentManager {
    StudentManager& sm;
    CourseManager& cm;
    bool prereqSatisfied(Student& s, Course& c){ for(const auto& pre: c.prereqs){ auto it=s.grades.find(pre); if(it==s.grades.end()) return false; if(it->second < 60.0) return false; } return true; }
public:
    EnrollmentManager(StudentManager& sm_, CourseManager& cm_): sm(sm_), cm(cm_){}
    int enroll(int sid, const string& code){ Student* s=sm.get(sid); Course* c=cm.get(code); if(!s||!c) return -1; if(s->courses.count(code)) return 1; if(!prereqSatisfied(*s,*c)) return -2; if((int)c->enrolled.size() < c->capacity){ c->enrolled.insert(sid); s->courses.insert(code); return 0; } if(c->waitset.count(sid)) return 2; c->waitlist.push(sid); c->waitset.insert(sid); return 3; }
    bool drop(int sid, const string& code){ Student* s=sm.get(sid); Course* c=cm.get(code); if(!s||!c) return false; bool was=false; if(c->enrolled.count(sid)){ c->enrolled.erase(sid); s->courses.erase(code); was=true; }
        queue<int> nq; while(!c->waitlist.empty()){ int x=c->waitlist.front(); c->waitlist.pop(); if(x==sid){ c->waitset.erase(x); continue; } nq.push(x); }
        c->waitlist.swap(nq);
        while((int)c->enrolled.size() < c->capacity && !c->waitlist.empty()){
            int nsid=c->waitlist.front(); c->waitlist.pop(); c->waitset.erase(nsid);
            Student* ns=sm.get(nsid); if(ns && !ns->courses.count(code)){ c->enrolled.insert(nsid); ns->courses.insert(code); }
        }
        return was;
    }
    vector<int> courseRoster(const string& code){ vector<int> v; Course* c=cm.get(code); if(!c) return v; for(int sid: c->enrolled) v.push_back(sid); return v; }
    vector<int> courseWaitlist(const string& code){ vector<int> v; Course* c=cm.get(code); if(!c) return v; queue<int> q=c->waitlist; while(!q.empty()){ v.push_back(q.front()); q.pop(); } return v; }
};

class GradeManager {
    StudentManager& sm;
    static double toGPoint(double mark){ double gp=mark/25.0; if(gp<0) gp=0; if(gp>4) gp=4; return gp; }
    void recompute(Student& s){ if(s.grades.empty()){ s.gpa=0.0; return; } double sum=0; for(auto& kv: s.grades) sum += toGPoint(kv.second); s.gpa = sum / s.grades.size(); }
public:
    GradeManager(StudentManager& sm_): sm(sm_){}
    bool setGrade(int sid, const string& code, double mark){ Student* s=sm.get(sid); if(!s) return false; if(mark<0) mark=0; if(mark>100) mark=100; auto it=s->grades.find(code); if(it==s->grades.end()){ s->gradeUndo.push({code,false,0}); s->grades[code]=mark; }
        else { s->gradeUndo.push({code,true,it->second}); it->second=mark; }
        recompute(*s); return true; }
    bool undo(int sid){ Student* s=sm.get(sid); if(!s||s->gradeUndo.empty()) return false; GradeAction a=s->gradeUndo.top(); s->gradeUndo.pop(); if(a.existed) s->grades[a.course]=a.prev; else s->grades.erase(a.course); recompute(*s); return true; }
    double gpaOf(int sid){ Student* s=sm.get(sid); if(!s) return 0.0; return s->gpa; }
};

class AttendanceManager {
    StudentManager& sm;
public:
    AttendanceManager(StudentManager& sm_): sm(sm_){}
    bool mark(int sid, const string& code, bool present){ Student* s=sm.get(sid); if(!s) return false; auto& rec=s->attendance[code]; rec.second += 1; if(present) rec.first += 1; return true; }
    double percent(int sid, const string& code){ Student* s=sm.get(sid); if(!s) return 0.0; auto it=s->attendance.find(code); if(it==s->attendance.end()||it->second.second==0) return 0.0; return (100.0*it->second.first)/it->second.second; }
};

// Improved input helpers: flush prompts and handle leftover newline so mixing >> and getline is safe.
static int readInt(){
    cout.flush();
    int x;
    while(!(cin>>x)){
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(),'\n');
        cout << "Invalid input. Enter an integer: " << flush;
    }
    // consume remainder of line (including newline) so subsequent getline works
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return x;
}
static double readDouble(){
    cout.flush();
    double x;
    while(!(cin>>x)){
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(),'\n');
        cout << "Invalid input. Enter a number: " << flush;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return x;
}
static string readLineTrim(){
    cout.flush();
    string s;
    // consume leading whitespace/newline, then getline
    std::getline(cin >> std::ws, s);
    // trim trailing CR/NL (Windows)
    while(!s.empty() && (s.back()=='\r' || s.back()=='\n')) s.pop_back();
    return s;
}

static void pressEnter(){
    cout<<"Press Enter to continue...";
    cout.flush();
    string tmp;
    std::getline(cin, tmp); // wait for user Enter
}

// Sorting helpers
static void insertionSortByGPA(vector<Student*>& a){ for(size_t i=1;i<a.size();++i){ Student* key=a[i]; size_t j=i; while(j>0 && a[j-1]->gpa < key->gpa){ a[j]=a[j-1]; --j;} a[j]=key; } }

static int partitionByAttendance(vector<Student*>& a, int l, int r, const string& code){ double pivot; {
    Student* s=a[r]; auto it=s->attendance.find(code); pivot = (it==s->attendance.end()||it->second.second==0)?0.0: (100.0*it->second.first)/it->second.second; }
    int i=l-1; for(int j=l;j<r;++j){ auto it=a[j]->attendance.find(code); double pj=(it==a[j]->attendance.end()||it->second.second==0)?0.0:(100.0*it->second.first)/it->second.second; if(pj>pivot){ ++i; swap(a[i],a[j]); } }
    swap(a[i+1],a[r]); return i+1; }
static void quickSortByAttendance(vector<Student*>& a, int l, int r, const string& code){ if(l<r){ int p=partitionByAttendance(a,l,r,code); quickSortByAttendance(a,l,p-1,code); quickSortByAttendance(a,p+1,r,code);} }

static void printStudentRow(const Student& s){ cout<<left<<setw(8)<<s.id<<setw(24)<<s.name.substr(0,23)<<setw(8)<<fixed<<setprecision(2)<<s.gpa<<"\n"; }
static void printCourseBrief(const Course& c){ cout<<left<<setw(10)<<c.code<<setw(28)<<c.name.substr(0,27)<<setw(8)<<c.capacity<<setw(8)<<c.enrolled.size()<<"\n"; }

int main(){
    ios::sync_with_stdio(false);
    // tie cin to cout so prompts shown before blocking reads
    cin.tie(&cout);

    StudentManager sm; CourseManager cm; EnrollmentManager em(sm,cm); GradeManager gm(sm); AttendanceManager am(sm);

    // Sample data initialization - Diverse student and course data

    // === STUDENTS (15 total) ===
    sm.addStudentAuto("Alice Johnson");        // ID 1
    sm.addStudentAuto("Bob Smith");            // ID 2
    sm.addStudentAuto("Catherine Lee");        // ID 3
    sm.addStudentAuto("David Chen");           // ID 4
    sm.addStudentAuto("Emma Wilson");          // ID 5
    sm.addStudentAuto("Frank Garcia");         // ID 6
    sm.addStudentAuto("Grace Martinez");       // ID 7
    sm.addStudentAuto("Henry Taylor");         // ID 8
    sm.addStudentAuto("Ivy Anderson");         // ID 9
    sm.addStudentAuto("Jack Robinson");        // ID 10
    sm.addStudentAuto("Karen White");          // ID 11
    sm.addStudentAuto("Leo Harris");           // ID 12
    sm.addStudentAuto("Maria Lopez");          // ID 13
    sm.addStudentAuto("Nathan Clark");         // ID 14
    sm.addStudentAuto("Olivia Brown");         // ID 15

    // === COURSES (10 total) ===
    cm.addCourse("CS101", "Intro to Programming", 5);      // Will be FULL
    cm.addCourse("MATH101", "College Algebra", 3);         // Will be FULL with waitlist
    cm.addCourse("ENG101", "English Composition", 8);      // 7/8 enrolled
    cm.addCourse("PHYS101", "Physics I", 6);               // 5/6 enrolled
    cm.addCourse("CS102", "Data Structures", 20);          // 4/20 enrolled
    cm.addCourse("MATH201", "Calculus I", 25);             // 6/25 enrolled
    cm.addCourse("CHEM101", "General Chemistry", 15);      // 3/15 enrolled
    cm.addCourse("HIST101", "World History", 40);          // 5/40 enrolled
    cm.addCourse("BIO101", "Biology I", 35);               // 2/35 enrolled
    cm.addCourse("ART101", "Art Appreciation", 50);        // 1/50 enrolled

    cm.addPrereq("CS102", "CS101");
    cm.addPrereq("MATH201", "MATH101");

    // === ENROLLMENTS ===
    em.enroll(1, "CS101");
    em.enroll(2, "CS101");
    em.enroll(3, "CS101");
    em.enroll(4, "CS101");
    em.enroll(5, "CS101");
    em.enroll(6, "CS101");  // Waitlisted
    em.enroll(7, "CS101");  // Waitlisted

    em.enroll(1, "MATH101");
    em.enroll(2, "MATH101");
    em.enroll(3, "MATH101");
    em.enroll(8, "MATH101");  // Waitlisted
    em.enroll(9, "MATH101");  // Waitlisted

    em.enroll(1, "ENG101");
    em.enroll(4, "ENG101");
    em.enroll(5, "ENG101");
    em.enroll(8, "ENG101");
    em.enroll(9, "ENG101");
    em.enroll(11, "ENG101");
    em.enroll(12, "ENG101");

    em.enroll(2, "PHYS101");
    em.enroll(3, "PHYS101");
    em.enroll(6, "PHYS101");
    em.enroll(7, "PHYS101");
    em.enroll(10, "PHYS101");

    em.enroll(1, "CS102");
    em.enroll(2, "CS102");
    em.enroll(3, "CS102");
    em.enroll(4, "CS102");

    em.enroll(1, "MATH201");
    em.enroll(2, "MATH201");
    em.enroll(3, "MATH201");
    em.enroll(4, "MATH201");
    em.enroll(5, "MATH201");
    em.enroll(7, "MATH201");

    em.enroll(6, "CHEM101");
    em.enroll(10, "CHEM101");
    em.enroll(11, "CHEM101");

    em.enroll(1, "HIST101");
    em.enroll(8, "HIST101");
    em.enroll(9, "HIST101");
    em.enroll(12, "HIST101");
    em.enroll(13, "HIST101");

    em.enroll(14, "BIO101");
    em.enroll(15, "BIO101");

    em.enroll(13, "ART101");

    // === GRADES ===
    gm.setGrade(1, "CS101", 96.0);
    gm.setGrade(1, "MATH101", 98.5);
    gm.setGrade(1, "ENG101", 94.0);
    gm.setGrade(1, "CS102", 95.5);
    gm.setGrade(1, "MATH201", 92.0);
    gm.setGrade(1, "HIST101", 97.0);

    gm.setGrade(2, "CS101", 93.0);
    gm.setGrade(2, "MATH101", 91.5);
    gm.setGrade(2, "PHYS101", 90.0);
    gm.setGrade(2, "CS102", 92.5);
    gm.setGrade(2, "MATH201", 94.0);

    gm.setGrade(3, "CS101", 95.5);
    gm.setGrade(3, "MATH101", 90.0);
    gm.setGrade(3, "PHYS101", 93.0);
    gm.setGrade(3, "CS102", 91.0);
    gm.setGrade(3, "MATH201", 90.5);

    gm.setGrade(4, "CS101", 82.0);
    gm.setGrade(4, "ENG101", 85.5);
    gm.setGrade(4, "CS102", 78.0);
    gm.setGrade(4, "MATH201", 80.0);

    gm.setGrade(5, "CS101", 88.0);
    gm.setGrade(5, "ENG101", 87.0);
    gm.setGrade(5, "MATH201", 84.5);

    gm.setGrade(6, "PHYS101", 79.0);
    gm.setGrade(6, "CHEM101", 82.5);

    gm.setGrade(7, "PHYS101", 85.0);
    gm.setGrade(7, "MATH201", 83.5);

    gm.setGrade(8, "ENG101", 68.0);
    gm.setGrade(8, "HIST101", 65.5);

    gm.setGrade(9, "ENG101", 62.0);
    gm.setGrade(9, "HIST101", 67.0);

    gm.setGrade(10, "PHYS101", 69.5);
    gm.setGrade(10, "CHEM101", 64.0);

    gm.setGrade(11, "ENG101", 58.0);
    gm.setGrade(11, "CHEM101", 55.5);

    gm.setGrade(12, "ENG101", 52.0);
    gm.setGrade(12, "HIST101", 59.0);

    // === ATTENDANCE RECORDS ===
    for(int i=0; i<10; i++) am.mark(1, "CS101", true);
    for(int i=0; i<10; i++) am.mark(1, "MATH101", true);
    for(int i=0; i<8; i++) am.mark(2, "CS101", true);
    am.mark(2, "CS101", false);
    am.mark(2, "CS101", false);
    for(int i=0; i<9; i++) am.mark(3, "PHYS101", true);
    am.mark(3, "PHYS101", false);

    for(int i=0; i<8; i++) am.mark(4, "CS101", true);
    for(int i=0; i<2; i++) am.mark(4, "CS101", false);
    for(int i=0; i<7; i++) am.mark(5, "ENG101", true);
    for(int i=0; i<2; i++) am.mark(5, "ENG101", false);
    for(int i=0; i<8; i++) am.mark(6, "PHYS101", true);
    for(int i=0; i<2; i++) am.mark(6, "PHYS101", false);

    for(int i=0; i<7; i++) am.mark(7, "PHYS101", true);
    for(int i=0; i<3; i++) am.mark(7, "PHYS101", false);
    for(int i=0; i<6; i++) am.mark(8, "ENG101", true);
    for(int i=0; i<4; i++) am.mark(8, "ENG101", false);
    for(int i=0; i<7; i++) am.mark(9, "ENG101", true);
    for(int i=0; i<3; i++) am.mark(9, "ENG101", false);

    for(int i=0; i<5; i++) am.mark(10, "PHYS101", true);
    for(int i=0; i<5; i++) am.mark(10, "PHYS101", false);
    for(int i=0; i<4; i++) am.mark(11, "ENG101", true);
    for(int i=0; i<6; i++) am.mark(11, "ENG101", false);

    for(int i=0; i<3; i++) am.mark(12, "ENG101", true);
    for(int i=0; i<7; i++) am.mark(12, "ENG101", false);
    for(int i=0; i<2; i++) am.mark(12, "HIST101", true);
    for(int i=0; i<8; i++) am.mark(12, "HIST101", false);

    while(true){
        system("CLS");
        cout<<"1. Students\n2. Courses\n3. Enrollment\n4. Grades\n5. Attendance\n6. Reports\n0. Exit\nChoice: ";
        int ch=readInt(); if(ch==0) break;
        if(ch==1){
            while(true){
                system("CLS");
                cout<<"1. Add Student\n2. Remove Student\n3. Update Name\n4. Search by ID\n5. Show All (By ID)\n6. Show All (By GPA)\n7. Transcript\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ cout<<"Name: "; string name=readLineTrim(); int assigned = sm.addStudentAuto(name); cout<<"Added with ID "<<assigned<<"\n"; }
                else if(c==2){ cout<<"ID: "; int id=readInt(); cout<<(sm.removeStudent(id)?"Removed\n":"Not found\n"); }
                else if(c==3){ cout<<"ID: "; int id=readInt(); Student* s=sm.get(id); if(!s) cout<<"Not found\n"; else { cout<<"New Name: "; string n=readLineTrim(); s->name=n; cout<<"Updated\n"; } }
                else if(c==4){ cout<<"ID: "; int id=readInt(); Student* s=sm.get(id); if(!s) cout<<"Not found\n"; else { cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(8)<<"GPA"<<"\n"; printStudentRow(*s);} }
                else if(c==5){ auto v=sm.listById(); cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(8)<<"GPA"<<"\n"; for(auto* s: v) printStudentRow(*s); }
                else if(c==6){ auto v=sm.listById(); for(auto* s: v){ s->gpa = gm.gpaOf(s->id);} insertionSortByGPA(v); cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(8)<<"GPA"<<"\n"; for(auto* s: v) printStudentRow(*s); }
                else if(c==7){
                    cout<<"ID: "; int id=readInt();
                    Student* s=sm.get(id);
                    if(!s) cout<<"Not found\n";
                    else {
                        cout<<"Transcript for "<<s->name<<" (GPA "<<fixed<<setprecision(2)<<s->gpa<<")\n";
                        for(auto& kv: s->grades){
                            cout<<kv.first<<": "<<kv.second<<"\n";
                        }
                    }
                }
                pressEnter();
            }
        }
        else if(ch==2){
            while(true){
                system("CLS");
                cout<<"1. Add Course\n2. Set Capacity\n3. Add Prerequisite\n4. Show Course\n5. Show All Courses\n6. Show Roster\n7. Show Waitlist\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Name: "; string name=readLineTrim(); cout<<"Capacity: "; int cap=readInt(); cout<<(cm.addCourse(code,name,cap)?"Added\n":"Failed\n"); }
                else if(c==2){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Capacity: "; int cap=readInt(); cout<<(cm.setCapacity(code,cap)?"Updated\n":"Not found\n"); }
                else if(c==3){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Prereq code: "; string pre; cin>>pre; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<(cm.addPrereq(code,pre)?"Added\n":"Failed\n"); }
                else if(c==4){
                    cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n');
                    Course* co = cm.get(code);
                    if(!co) {
                        cout<<"Not found\n";
                    } else {
                        cout<<left<<setw(10)<<"Code"<<setw(28)<<"Name"<<setw(8)<<"Cap"<<setw(8)<<"Enr"<<"\n";
                        printCourseBrief(*co);
                        cout<<"Prereqs: ";
                        if(co->prereqs.empty()) {
                            cout<<"None\n";
                        } else {
                            bool f=true;
                            for(const auto& p: co->prereqs){ if(!f) cout<<", "; cout<<p; f=false; }
                            cout<<"\n";
                        }
                    }
                }
                else if(c==5){ auto v=cm.all(); cout<<left<<setw(10)<<"Code"<<setw(28)<<"Name"<<setw(8)<<"Cap"<<setw(8)<<"Enr"<<"\n"; for(auto* co: v) printCourseBrief(*co); }
                else if(c==6){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); auto ids=em.courseRoster(code); if(ids.empty()) cout<<"None\n"; else { for(size_t i=0;i<ids.size();++i){ if(i) cout<<", "; cout<<ids[i]; } cout<<"\n"; } }
                else if(c==7){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); auto wl=em.courseWaitlist(code); if(wl.empty()) cout<<"None\n"; else { for(size_t i=0;i<wl.size();++i){ if(i) cout<<", "; cout<<wl[i]; } cout<<"\n"; } }
                pressEnter();
            }
        }
        else if(ch==3){
            while(true){
                system("CLS");
                cout<<"1. Enroll\n2. Drop\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ cout<<"Student ID: "; int sid=readInt(); cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); int r=em.enroll(sid,code); if(r==0) cout<<"Enrolled\n"; else if(r==3) cout<<"Added to waitlist\n"; else if(r==1) cout<<"Already enrolled\n"; else if(r==2) cout<<"Already waitlisted\n"; else if(r==-2) cout<<"Prerequisites not satisfied\n"; else cout<<"Failed\n"; }
                else if(c==2){ cout<<"Student ID: "; int sid=readInt(); cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<(em.drop(sid,code)?"Dropped\n":"Failed\n"); }
                pressEnter();
            }
        }
        else if(ch==4){
            while(true){
                system("CLS");
                cout<<"1. Set/Update Grade\n2. Undo Last Grade\n3. GPA of Student\n4. Merit List by GPA\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ cout<<"Student ID: "; int sid=readInt(); cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Mark (0-100): "; double m=readDouble(); cout<<(gm.setGrade(sid,code,m)?"Saved\n":"Failed\n"); }
                else if(c==2){ cout<<"Student ID: "; int sid=readInt(); cout<<(gm.undo(sid)?"Undone\n":"Failed\n"); }
                else if(c==3){ cout<<"Student ID: "; int sid=readInt(); cout<<fixed<<setprecision(2)<<gm.gpaOf(sid)<<"\n"; }
                else if(c==4){ auto lst=sm.listById(); for(auto* s: lst) s->gpa=gm.gpaOf(s->id); insertionSortByGPA(lst); cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(8)<<"GPA"<<"\n"; for(auto* s: lst) printStudentRow(*s); }
                pressEnter();
            }
        }
        else if(ch==5){
            while(true){
                system("CLS");
                cout<<"1. Mark Attendance\n2. Show Attendance%\n3. Rank by Attendance (per course)\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ cout<<"Student ID: "; int sid=readInt(); cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Present? (1/0): "; int p=readInt(); cout<<(am.mark(sid,code,p==1)?"Saved\n":"Failed\n"); }
                else if(c==2){ cout<<"Student ID: "; int sid=readInt(); cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<fixed<<setprecision(2)<<am.percent(sid,code)<<"%\n"; }
                else if(c==3){ cout<<"Course Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); vector<Student*> arr; Course* co=cm.get(code); if(!co) { cout<<"Not found\n"; }
                    else { for(int sid: co->enrolled){ auto* s=sm.get(sid); if(s) arr.push_back(s);} if(arr.empty()) cout<<"None\n"; else { quickSortByAttendance(arr,0,(int)arr.size()-1,code); cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(10)<<"Attend%"<<"\n"; for(auto* s: arr){ double pct=am.percent(s->id,code); cout<<left<<setw(8)<<s->id<<setw(24)<<s->name.substr(0,23)<<setw(10)<<fixed<<setprecision(2)<<pct<<"\n"; } } } }
                pressEnter();
            }
        }
        else if(ch==6){
            while(true){
                system("CLS");
                cout<<"1. Students By ID (BST inorder)\n2. Course Roster\n3. Course Waitlist\n0. Back to Main Menu\nChoice: ";
                int c=readInt();
                if(c==0) break;
                if(c==1){ auto v=sm.listById(); cout<<left<<setw(8)<<"ID"<<setw(24)<<"Name"<<setw(8)<<"GPA"<<"\n"; for(auto* s: v) printStudentRow(*s); }
                else if(c==2){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); auto ids=em.courseRoster(code); if(ids.empty()) cout<<"None\n"; else { for(size_t i=0;i<ids.size();++i){ if(i) cout<<", "; cout<<ids[i]; } cout<<"\n"; } }
                else if(c==3){ cout<<"Code: "; string code; cin>>code; cin.ignore(numeric_limits<streamsize>::max(),'\n'); auto wl=em.courseWaitlist(code); if(wl.empty()) cout<<"None\n"; else { for(size_t i=0;i<wl.size();++i){ if(i) cout<<", "; cout<<wl[i]; } cout<<"\n"; } }
                pressEnter();
            }
        }
    }
    return 0;
}
