#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <limits>
#include <vector>

// All times are discrete ticks; lower numeric priority means higher priority.
struct Process
{
    int id, parent, priority, memory, arrival, burst, remaining, first = -1, finish = -1;
    int heapIndex = -1;
    int waiting = 0;
    std::string state = "READY";
    Process *firstChild = nullptr;
    Process *nextSibling = nullptr;
};

// An AVL tree keeps active processes searchable by their PID.
class Registry
{
    struct Node
    {
        Process *p;
        Node *left = nullptr, *right = nullptr;
        int height = 1;
        explicit Node(Process *v) : p(v) {}
    };
    Node *root = nullptr;
    static int h(Node *n) { return n ? n->height : 0; }
    static void fix(Node *n) { n->height = 1 + std::max(h(n->left), h(n->right)); }
    static Node *right(Node *y)
    {
        Node *x = y->left;
        y->left = x->right;
        x->right = y;
        fix(y);
        fix(x);
        return x;
    }
    static Node *left(Node *x)
    {
        Node *y = x->right;
        x->right = y->left;
        y->left = x;
        fix(x);
        fix(y);
        return y;
    }
    static Node *balance(Node *n)
    {
        if (!n)
            return n;
        fix(n);
        int b = h(n->left) - h(n->right);
        if (b > 1)
        {
            if (h(n->left->left) < h(n->left->right))
                n->left = left(n->left);
            return right(n);
        }
        if (b < -1)
        {
            if (h(n->right->right) < h(n->right->left))
                n->right = right(n->right);
            return left(n);
        }
        return n;
    }
    static Node *insert(Node *n, Process *p)
    {
        if (!n)
            return new Node(p);
        if (p->id < n->p->id)
            n->left = insert(n->left, p);
        else
            n->right = insert(n->right, p);
        return balance(n);
    }
    static Node *erase(Node *n, int id)
    {
        if (!n)
            return nullptr;
        if (id < n->p->id)
            n->left = erase(n->left, id);
        else if (id > n->p->id)
            n->right = erase(n->right, id);
        else
        {
            if (!n->left || !n->right)
            {
                Node *next = n->left ? n->left : n->right;
                delete n;
                return next;
            }
            Node *s = n->right;
            while (s->left)
                s = s->left;
            n->p = s->p;
            n->right = erase(n->right, s->p->id);
        }
        return balance(n);
    }
    static void clear(Node *n)
    {
        if (n)
        {
            clear(n->left);
            clear(n->right);
            delete n;
        }
    }
    static void show(Node *n)
    {
        if (n)
        {
            show(n->left);
            auto p = n->p;
            std::cout << p->id << "  " << p->state << "  priority=" << p->priority << "  remaining=" << p->remaining << "  memory=" << p->memory << "\n";
            show(n->right);
        }
    }

public:
    ~Registry() { clear(root); }
    void add(Process *p) { root = insert(root, p); }
    void remove(int id) { root = erase(root, id); }
    Process *find(int id) const
    {
        Node *n = root;
        while (n && n->p->id != id)
            n = id < n->p->id ? n->left : n->right;
        return n ? n->p : nullptr;
    }
    void show() const
    {
        if (!root)
            std::cout << "No active processes.\n";
        else
            show(root);
    }
    static void incrementWaiting(Node *n)
    {
        if (n)
        {
            incrementWaiting(n->left);
            if (n->p->state == "READY")
                ++n->p->waiting;
            incrementWaiting(n->right);
        }
    }
    void incrementWaiting() { incrementWaiting(root); }
};

// This min-heap selects ready processes by priority or arrival time.
class Heap
{
    Process **data = nullptr;
    int count = 0, capacity = 0;
    bool fcfs;
    // Lower priority values run first; arrival time and PID break ties.
    bool before(Process *a, Process *b) const
    {
        if (!fcfs && a->priority != b->priority)
            return a->priority < b->priority;
        if (a->arrival != b->arrival)
            return a->arrival < b->arrival;
        return a->id < b->id;
    }
    void swapAt(int a, int b)
    {
        std::swap(data[a], data[b]);
        data[a]->heapIndex = a;
        data[b]->heapIndex = b;
    }
    void up(int i)
    {
        while (i > 0 && before(data[i], data[(i - 1) / 2]))
        {
            swapAt(i, (i - 1) / 2);
            i = (i - 1) / 2;
        }
    }
    void down(int i)
    {
        for (;;)
        {
            int l = 2 * i + 1, r = l + 1, b = i;
            if (l < count && before(data[l], data[b]))
                b = l;
            if (r < count && before(data[r], data[b]))
                b = r;
            if (b == i)
                break;
            swapAt(i, b);
            i = b;
        }
    }

public:
    explicit Heap(bool useFcfs = false) : fcfs(useFcfs) {}
    ~Heap() { delete[] data; }
    Process *top() const { return count ? data[0] : nullptr; }
    void show() const
    {
        if (!count)
        {
            std::cout << "Ready queue is empty.\n";
            return;
        }
        std::cout << "Ready processes (heap order):\n";
        for (int i = 0; i < count; ++i)
            std::cout << "PID " << data[i]->id << " priority=" << data[i]->priority << " remaining=" << data[i]->remaining << "\n";
    }
    void push(Process *p)
    {
        if (count == capacity)
        {
            int c = capacity ? capacity * 2 : 8;
            Process **a = new Process *[c];
            for (int i = 0; i < count; ++i)
                a[i] = data[i];
            delete[] data;
            data = a;
            capacity = c;
        }
        data[count] = p;
        p->heapIndex = count;
        up(count++);
    }
    void remove(Process *p)
    {
        int i = p->heapIndex;
        if (i < 0 || i >= count || data[i] != p)
            return;
        swapAt(i, count - 1);
        --count;
        p->heapIndex = -1;
        if (i < count)
        {
            Process *moved = data[i];
            up(i);
            down(moved->heapIndex);
        }
    }
    Process *pop()
    {
        Process *p = top();
        if (p)
            remove(p);
        return p;
    }
};

// Chained hash table owns all process records, including completed ones.
class History
{
    struct Entry
    {
        Process *p;
        Entry *next;
    };
    static const int SIZE = 127;
    Entry *buckets[SIZE]{};

public:
    ~History()
    {
        for (auto &head : buckets)
            while (head)
            {
                Entry *n = head->next;
                delete head->p;
                delete head;
                head = n;
            }
    }
    void add(Process *p)
    {
        int i = p->id % SIZE;
        buckets[i] = new Entry{p, buckets[i]};
    }
    Process *find(int id) const
    {
        if (id <= 0)
            return nullptr;
        for (Entry *e = buckets[id % SIZE]; e; e = e->next)
            if (e->p->id == id)
                return e->p;
        return nullptr;
    }
};

// The scheduler owns the simulated clock, execution slots and resources.
class Scheduler
{
    History records;
    Registry active;
    Heap ready;
    std::vector<Process *> running;
    int slots;
    Process *roots = nullptr;
    struct Waiter
    {
        Process *process;
        Waiter *next;
    };
    struct Resource
    {
        int id;
        Process *owner;
        Waiter *head, *tail;
        Resource *next;
    };
    Resource *resources = nullptr;
    Resource *resource(int id)
    {
        for (Resource *r = resources; r; r = r->next)
            if (r->id == id)
                return r;
        return nullptr;
    }
    Resource *waitingFor(Process *p) const
    {
        for (Resource *r = resources; r; r = r->next)
            for (Waiter *w = r->head; w; w = w->next)
                if (w->process == p)
                    return r;
        return nullptr;
    }
    // A blocked process depends on the owner of its requested resource.
    Process *dependency(Process *p) const
    {
        Resource *r = waitingFor(p);
        return r ? r->owner : nullptr;
    }
    void releaseResource(Resource *r)
    {
        r->owner = nullptr;
        // Grant the resource to the first waiting process (FIFO).
        if (r->head)
        {
            Waiter *w = r->head;
            r->head = w->next;
            if (!r->head)
                r->tail = nullptr;
            r->owner = w->process;
            r->owner->state = "READY";
            ready.push(r->owner);
            log(r->owner->id, "RESOURCE GRANTED");
            delete w;
        }
    }
    void removeWaiter(Process *p)
    {
        for (Resource *r = resources; r; r = r->next)
        {
            Waiter *prev = nullptr;
            for (Waiter *w = r->head; w;)
            {
                if (w->process == p)
                {
                    if (prev)
                        prev->next = w->next;
                    else
                        r->head = w->next;
                    if (r->tail == w)
                        r->tail = prev;
                    delete w;
                    break;
                }
                prev = w;
                w = w->next;
            }
        }
    }
    struct Event
    {
        int time, pid;
        std::string description;
        Event *next;
    };
    Event *events = nullptr, *lastEvent = nullptr;
    struct Slice
    {
        int time, pid;
        Slice *next;
    };
    Slice *timeline = nullptr, *lastSlice = nullptr;
    void recordSlice(int pid)
    {
        Slice *s = new Slice{now, pid, nullptr};
        if (lastSlice)
            lastSlice->next = s;
        else
            timeline = s;
        lastSlice = s;
    }
    void log(int pid, const std::string &description)
    {
        Event *e = new Event{now, pid, description, nullptr};
        if (lastEvent)
            lastEvent->next = e;
        else
            events = e;
        lastEvent = e;
    }
    int now = 0, nextId = 1, totalMemory, used = 0, completed = 0, busy = 0;
    long long totalWait = 0, totalTurn = 0, totalResponse = 0;
    bool fcfs;
    void finish(Process *p, const std::string &state)
    {
        if (p->heapIndex >= 0)
            ready.remove(p);
        running.erase(std::remove(running.begin(), running.end(), p), running.end());
        removeWaiter(p);
        for (Resource *r = resources; r; r = r->next)
            if (r->owner == p)
                releaseResource(r);
        p->state = state;
        p->finish = now;
        used -= p->memory;
        active.remove(p->id);
        log(p->id, state);
        if (state == "COMPLETED")
        {
            ++completed;
            totalTurn += now - p->arrival;
            totalWait += p->waiting;
            totalResponse += p->first - p->arrival;
        }
        std::cout << "t=" << now << " PID " << p->id << " " << state << "\n";
    }

public:
    explicit Scheduler(int memory, bool useFcfs = false, int slotCount = 2) : ready(useFcfs), slots(slotCount), totalMemory(memory), fcfs(useFcfs) {}
    ~Scheduler()
    {
        while (events)
        {
            Event *next = events->next;
            delete events;
            events = next;
        }
        while (timeline)
        {
            Slice *next = timeline->next;
            delete timeline;
            timeline = next;
        }
        while (resources)
        {
            Resource *next = resources->next;
            while (resources->head)
            {
                Waiter *w = resources->head;
                resources->head = w->next;
                delete w;
            }
            delete resources;
            resources = next;
        }
    }
    void add(int priority, int memory, int burst, int parent = 0)
    {
        if (priority < 0 || priority > 99 || memory <= 0 || burst <= 0 || memory > totalMemory - used || nextId == std::numeric_limits<int>::max())
        {
            std::cout << "Invalid values or insufficient memory.\n";
            return;
        }
        if (parent && !active.find(parent))
        {
            std::cout << "Parent must be active.\n";
            return;
        }
        // Memory is reserved on admission, not when a process gets a CPU slot.
        Process *p = new Process{nextId++, parent, priority, memory, now, burst, burst};
        records.add(p);
        active.add(p);
        ready.push(p);
        used += memory;
        Process **siblings = parent ? &active.find(parent)->firstChild : &roots;
        p->nextSibling = *siblings;
        *siblings = p;
        log(p->id, "CREATED");
        std::cout << "Created PID " << p->id << " at t=" << now << "\n";
    }
    // Advance all occupied execution slots together for the requested ticks.
    void tick(int count)
    {
        if (count <= 0 || count > std::numeric_limits<int>::max() - now)
        {
            std::cout << "Ticks must be positive and within the clock limit.\n";
            return;
        }
        for (int i = 0; i < count; ++i)
        {
            const std::vector<Process *> previous = running;
            // Priority scheduling reselects each tick; FCFS keeps running tasks.
            if (!fcfs)
            {
                for (Process *p : running)
                {
                    p->state = "READY";
                    ready.push(p);
                }
                running.clear();
            }
            while (static_cast<int>(running.size()) < slots && ready.top())
            {
                Process *p = ready.pop();
                p->state = "RUNNING";
                running.push_back(p);
                if (std::find(previous.begin(), previous.end(), p) == previous.end())
                {
                    log(p->id, "DISPATCHED");
                    if (p->first < 0)
                        p->first = now;
                }
            }
            if (!fcfs)
                for (Process *p : previous)
                    if (p->state == "READY")
                        log(p->id, "PREEMPTED");
            // Only processes still in the ready queue accumulate waiting time.
            active.incrementWaiting();
            if (running.empty())
            {
                recordSlice(0);
                std::cout << "[" << now << "," << now + 1 << ") IDLE\n";
                ++now;
                continue;
            }
            std::cout << "[" << now << "," << now + 1 << ")";
            for (Process *p : running)
            {
                recordSlice(p->id);
                std::cout << " PID " << p->id;
                --p->remaining;
            }
            std::cout << "\n";
            ++busy;
            ++now;
            // finish() changes the running list, so collect completed tasks first.
            std::vector<Process *> finished;
            for (Process *p : running)
                if (p->remaining == 0)
                    finished.push_back(p);
            for (Process *p : finished)
                finish(p, "COMPLETED");
        }
    }
    void suspend(int id)
    {
        Process *p = active.find(id);
        if (!p || p->state == "SUSPENDED" || p->state == "BLOCKED")
        {
            std::cout << "Cannot suspend PID.\n";
            return;
        }
        if (p->heapIndex >= 0)
            ready.remove(p);
        running.erase(std::remove(running.begin(), running.end(), p), running.end());
        p->state = "SUSPENDED";
        log(id, "SUSPENDED");
        std::cout << "Suspended PID " << id << "\n";
    }
    void resume(int id)
    {
        Process *p = active.find(id);
        if (!p || p->state != "SUSPENDED")
        {
            std::cout << "Cannot resume PID.\n";
            return;
        }
        p->state = "READY";
        ready.push(p);
        log(id, "RESUMED");
        std::cout << "Resumed PID " << id << "\n";
    }
    void kill(int id)
    {
        Process *p = active.find(id);
        if (!p)
        {
            std::cout << "PID is not active.\n";
            return;
        }
        finish(p, "TERMINATED");
    }
    void list() const
    {
        std::cout << "Time " << now << ", memory " << used << "/" << totalMemory << "\n";
        active.show();
    }
    void queue() const { ready.show(); }
    void history(int id) const
    {
        Process *p = records.find(id);
        if (!p)
        {
            std::cout << "Unknown PID.\n";
            return;
        }
        std::cout << "PID " << p->id << " state=" << p->state << " parent=" << p->parent << " arrival=" << p->arrival << " first=" << p->first << " finish=" << p->finish << " remaining=" << p->remaining << " waiting=" << p->waiting << "\n";
    }
    static void showTree(Process *p, int depth)
    {
        for (; p; p = p->nextSibling)
        {
            for (int i = 0; i < depth; ++i)
                std::cout << "  ";
            std::cout << p->id << " (" << p->state << ")\n";
            showTree(p->firstChild, depth + 1);
        }
    }
    void tree() const
    {
        if (!roots)
            std::cout << "No processes.\n";
        else
            showTree(roots, 0);
    }
    void logEvents() const
    {
        if (!events)
            std::cout << "No events.\n";
        for (Event *e = events; e; e = e->next)
            std::cout << "t=" << e->time << " PID " << e->pid << " " << e->description << "\n";
    }
    void createResource(int id)
    {
        if (id <= 0 || resource(id))
        {
            std::cout << "Invalid or duplicate resource ID.\n";
            return;
        }
        resources = new Resource{id, nullptr, nullptr, nullptr, resources};
        std::cout << "Created resource " << id << "\n";
    }
    void request(int pid, int id)
    {
        Process *p = active.find(pid);
        Resource *r = resource(id);
        if (!p || !r || p->state == "BLOCKED" || p->state == "SUSPENDED" || r->owner == p)
        {
            std::cout << "Invalid resource request.\n";
            return;
        }
        if (!r->owner)
        {
            r->owner = p;
            log(pid, "RESOURCE ACQUIRED");
            std::cout << "PID " << pid << " acquired resource " << id << "\n";
            return;
        }
        Waiter *w = new Waiter{p, nullptr};
        if (r->tail)
            r->tail->next = w;
        else
            r->head = w;
        r->tail = w;
        if (p->heapIndex >= 0)
            ready.remove(p);
        running.erase(std::remove(running.begin(), running.end(), p), running.end());
        p->state = "BLOCKED";
        log(pid, "BLOCKED ON RESOURCE");
        std::cout << "PID " << pid << " blocked on resource " << id << "\n";
    }
    void release(int pid, int id)
    {
        Process *p = active.find(pid);
        Resource *r = resource(id);
        if (!p || !r || r->owner != p || p->state == "BLOCKED" || p->state == "SUSPENDED")
        {
            std::cout << "Cannot release resource.\n";
            return;
        }
        releaseResource(r);
        log(pid, "RESOURCE RELEASED");
        std::cout << "PID " << pid << " released resource " << id << "\n";
    }
    void showResources() const
    {
        if (!resources)
            std::cout << "No resources.\n";
        for (Resource *r = resources; r; r = r->next)
        {
            std::cout << "Resource " << r->id << " owner=" << (r->owner ? r->owner->id : 0) << " waiters=";
            for (Waiter *w = r->head; w; w = w->next)
                std::cout << w->process->id << " ";
            std::cout << "\n";
        }
    }
    // Follow resource-owner dependencies; a cycle means a deadlock exists.
    void detectDeadlock() const
    {
        bool found = false;
        for (Resource *r = resources; r; r = r->next)
            for (Waiter *w = r->head; w; w = w->next)
            {
                Process *slow = w->process;
                Process *fast = w->process;
                do
                {
                    slow = dependency(slow);
                    fast = dependency(fast);
                    if (fast)
                        fast = dependency(fast);
                } while (slow && fast && slow != fast);
                if (slow && fast)
                {
                    found = true;
                    break;
                }
            }
        std::cout << (found ? "Deadlock detected.\n" : "No deadlock detected.\n");
    }
    void stats() const
    {
        std::cout << "Completed: " << completed << "\n";
        if (completed)
            std::cout << "Average turnaround: " << double(totalTurn) / completed << "; waiting: " << double(totalWait) / completed << "; response: " << double(totalResponse) / completed << " ticks\n";
        std::cout << "CPU utilization: " << (now ? 100.0 * busy / now : 0.0) << "%; throughput: " << (now ? double(completed) / now : 0.0) << " processes/tick\n";
    }
    // Machine mode sends the browser a JSON snapshot through standard output.
    void snapshot() const
    {
        std::cout << "@STATE@{\"time\":" << now << ",\"used\":" << used << ",\"capacity\":" << totalMemory << ",\"running\":" << (running.empty() ? 0 : running.front()->id) << ",\"slots\":" << slots << ",\"runningPids\":[";
        for (size_t i = 0; i < running.size(); ++i)
        {
            if (i)
                std::cout << ",";
            std::cout << running[i]->id;
        }
        std::cout << "],\"completed\":" << completed << ",\"busy\":" << busy << ",\"policy\":\"" << (fcfs ? "fcfs" : "priority") << "\",\"processes\":[";
        bool first = true;
        for (int id = 1; id < nextId; ++id)
        {
            Process *p = records.find(id);
            if (!p)
                continue;
            if (!first)
                std::cout << ",";
            first = false;
            std::cout << "{\"id\":" << p->id << ",\"parent\":" << p->parent << ",\"priority\":" << p->priority << ",\"memory\":" << p->memory << ",\"arrival\":" << p->arrival << ",\"burst\":" << p->burst << ",\"remaining\":" << p->remaining << ",\"waiting\":" << p->waiting << ",\"first\":" << p->first << ",\"finish\":" << p->finish << ",\"state\":\"" << p->state << "\"}";
        }
        std::cout << "],\"resources\":[";
        first = true;
        for (Resource *r = resources; r; r = r->next)
        {
            if (!first)
                std::cout << ",";
            first = false;
            std::cout << "{\"id\":" << r->id << ",\"owner\":" << (r->owner ? r->owner->id : 0) << ",\"waiters\":[";
            bool f = true;
            for (Waiter *w = r->head; w; w = w->next)
            {
                if (!f)
                    std::cout << ",";
                f = false;
                std::cout << w->process->id;
            }
            std::cout << "]}";
        }
        std::cout << "],\"timeline\":[";
        first = true;
        for (Slice *s = timeline; s; s = s->next)
        {
            if (!first)
                std::cout << ",";
            first = false;
            std::cout << "{\"time\":" << s->time << ",\"pid\":" << s->pid << "}";
        }
        std::cout << "],\"events\":[";
        first = true;
        for (Event *e = events; e; e = e->next)
        {
            if (!first)
                std::cout << ",";
            first = false;
            std::cout << "{\"time\":" << e->time << ",\"pid\":" << e->pid << ",\"description\":\"" << e->description << "\"}";
        }
        std::cout << "]}" << std::endl;
    }
};

static void help() { std::cout << "Commands:\n  add PRIORITY MEMORY BURST [PARENT_PID]\n  tick [COUNT]\n  list | queue | tree | log | history PID | suspend PID | resume PID | kill PID | stats\n  resource ID | request PID ID | release PID ID | resources | deadlock\n  help | quit\nPriority 0 is highest; processes are simulated, not OS processes.\nEach tick runs up to the configured number of slots; memory is reserved when a process is added.\n"; }
int main(int argc, char **argv)
{
    bool fcfs = false, machine = false;
    int memory = 1024, slots = 2;
    for (int i = 1; i < argc; ++i)
    {
        std::string a = argv[i];
        if (a == "--fcfs")
            fcfs = true;
        else if (a == "--machine")
            machine = true;
        else if ((a == "--memory" || a == "--slots") && i + 1 < argc)
        {
            std::istringstream value(argv[++i]);
            int n;
            char extra;
            if (!(value >> n) || value >> extra || n <= 0 || (a == "--slots" && n > 256))
            {
                std::cerr << "Memory must be positive; slots must be between 1 and 256.\n";
                return 1;
            }
            if (a == "--memory")
                memory = n;
            else
                slots = n;
        }
        else
        {
            std::cerr << "Usage: scheduler [--fcfs] [--machine] [--memory UNITS] [--slots COUNT]\n";
            return 1;
        }
    }
    Scheduler scheduler(memory, fcfs, slots);
    if (!machine)
    {
        std::cout << "Scheduler Simulator (memory: " << memory << " units, slots: " << slots << ", policy: " << (fcfs ? "FCFS" : "priority") << ")\n";
        help();
    }
    std::string line;
    while (true)
    {
        if (!machine)
            std::cout << "> ";
        if (!std::getline(std::cin, line))
            break;
        std::istringstream in(line);
        std::string cmd;
        in >> cmd;
        if (cmd.empty())
            continue;
        if (machine && cmd == "snapshot")
        {
            scheduler.snapshot();
            continue;
        }
        if (cmd == "quit" || cmd == "exit")
            break;
        else if (cmd == "help")
            help();
        else if (cmd == "add")
        {
            int p, m, b, parent = 0;
            std::string extra;
            if (!(in >> p >> m >> b))
            {
                std::cout << "Usage: add PRIORITY MEMORY BURST [PARENT_PID]\n";
                continue;
            }
            if (in >> extra)
            {
                std::istringstream value(extra);
                char trailing;
                if (!(value >> parent) || value >> trailing || parent <= 0 || (in >> extra))
                {
                    std::cout << "Invalid parent PID or extra argument.\n";
                    continue;
                }
            }
            scheduler.add(p, m, b, parent);
        }
        else if (cmd == "tick")
        {
            int n = 1;
            std::string arg, extra;
            if (in >> arg)
            {
                std::istringstream value(arg);
                char trailing;
                if (!(value >> n) || value >> trailing || (in >> extra))
                {
                    std::cout << "Usage: tick [COUNT]\n";
                    continue;
                }
            }
            scheduler.tick(n);
        }
        else if (cmd == "list")
            scheduler.list();
        else if (cmd == "queue")
            scheduler.queue();
        else if (cmd == "tree")
            scheduler.tree();
        else if (cmd == "log")
            scheduler.logEvents();
        else if (cmd == "stats")
            scheduler.stats();
        else if (cmd == "resources")
            scheduler.showResources();
        else if (cmd == "deadlock")
            scheduler.detectDeadlock();
        else if (cmd == "resource")
        {
            int id;
            if (in >> id)
                scheduler.createResource(id);
            else
                std::cout << "Resource ID required.\n";
        }
        else if (cmd == "request" || cmd == "release")
        {
            int pid, id;
            if (!(in >> pid >> id))
            {
                std::cout << "PID and resource ID required.\n";
                continue;
            }
            if (cmd == "request")
                scheduler.request(pid, id);
            else
                scheduler.release(pid, id);
        }
        else if (cmd == "history" || cmd == "suspend" || cmd == "resume" || cmd == "kill")
        {
            int id;
            if (!(in >> id))
            {
                std::cout << "PID required.\n";
                continue;
            }
            if (cmd == "history")
                scheduler.history(id);
            else if (cmd == "suspend")
                scheduler.suspend(id);
            else if (cmd == "resume")
                scheduler.resume(id);
            else
                scheduler.kill(id);
        }
        else
            std::cout << "Unknown command; type help.\n";
    }
}
