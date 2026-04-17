#include<iostream>
#include<fstream>
#include<cstdlib>
#include<set>

using namespace std;

// one slot in the cache
class Entry {
public:
  Entry();
  ~Entry();

  void set_tag(int _tag)      { tag = _tag; }
  int  get_tag()              { return tag; }

  void set_valid(bool _valid) { valid = _valid; }
  bool get_valid()            { return valid; }

  void set_ref(int _ref)      { ref = _ref; }
  int  get_ref()              { return ref; }

private:
  bool valid;
  unsigned tag;
  int ref;
};

Entry::Entry() {
  valid = false;
  tag   = 0;
  ref   = 0;
}

Entry::~Entry() { }


// the cache
class Cache {
public:
  Cache(int num_entries, int associativity, int block_size);
  ~Cache();

  void display(ofstream& outfile);

  int get_index(unsigned long addr);
  int get_tag(unsigned long addr);

  bool hit(unsigned long addr);
  string classify_miss(unsigned long addr);
  void update(unsigned long addr);

private:
  int assoc;
  unsigned num_entries;
  int num_sets;
  int block_size;
  Entry **entries;
  int *next_replace;
  set<unsigned long> seen_blocks; // tracks every block we have seen
};

Cache::Cache(int _num_entries, int _assoc, int _block_size) {
  num_entries = _num_entries;
  assoc       = _assoc;
  block_size  = _block_size;
  num_sets    = num_entries / assoc;

  // make the 2D array of entries
  entries = new Entry*[num_sets];
  for (int i = 0; i < num_sets; i++) {
    entries[i] = new Entry[assoc];
  }

  // start replacement counter at 0 for each set
  next_replace = new int[num_sets];
  for (int i = 0; i < num_sets; i++) {
    next_replace[i] = 0;
  }
}

Cache::~Cache() {
  for (int i = 0; i < num_sets; i++) {
    delete[] entries[i];
  }
  delete[] entries;
  delete[] next_replace;
}

// get whihc set this address maps to
int Cache::get_index(unsigned long addr) {
  unsigned long block_addr = addr / block_size;
  return block_addr % num_sets;
}

// get the tag for this address
int Cache::get_tag(unsigned long addr) {
  unsigned long block_addr = addr / block_size;
  return block_addr / num_sets;
}

// check if address is already in cache
bool Cache::hit(unsigned long addr) {
  int index = get_index(addr);
  int tag   = get_tag(addr);

  for (int way = 0; way < assoc; way++) {
    if (entries[index][way].get_valid() && entries[index][way].get_tag() == tag) {
      return true;
    }
  }
  return false;
}

// figure out what kind of miss this is
string Cache::classify_miss(unsigned long addr) {
  unsigned long block_addr = addr / block_size;

  // never seen this block before
  if (seen_blocks.find(block_addr) == seen_blocks.end()) {
    return "COMPULSORY";
  }

  // check if every slot in the cache is full
  bool cache_full = true;
  for (int i = 0; i < num_sets; i++) {
    for (int way = 0; way < assoc; way++) {
      if (!entries[i][way].get_valid()) {
        cache_full = false;
        break;
      }
    }
    if (!cache_full) break;
  }

  if (cache_full) {
    return "CAPACITY";
  }

  return "CONFLICT";
}

// load a missed address into the cache
void Cache::update(unsigned long addr) {
  int index = get_index(addr);
  int tag   = get_tag(addr);
  unsigned long block_addr = addr / block_size;

  seen_blocks.insert(block_addr);

  int replace_way = next_replace[index];
  entries[index][replace_way].set_tag(tag);
  entries[index][replace_way].set_valid(true);

  // move to next slot for this set
  next_replace[index] = (next_replace[index] + 1) % assoc;
}

void Cache::display(ofstream& outfile) {
  outfile << "\n--- Cache State ---" << endl;
  for (int i = 0; i < num_sets; i++) {
    outfile << "Set " << i << ": ";
    for (int way = 0; way < assoc; way++) {
      if (entries[i][way].get_valid())
        outfile << "[tag=" << entries[i][way].get_tag() << "] ";
      else
        outfile << "[invalid] ";
    }
    outfile << endl;
  }
  outfile << "-------------------\n" << endl;
}


int main(int argc, char* argv[]) {

  if (argc < 4) {
    cout << "Usage: " << endl;
    cout << "   ./cache_sim num_entries associativity filename [block_size]" << endl;
    return 0;
  }

  unsigned entries      = atoi(argv[1]);
  unsigned assoc        = atoi(argv[2]);
  string input_filename = argv[3];
  int block_size        = (argc >= 5) ? atoi(argv[4]) : 1; // default block size is 1

  cout << "Number of entries: " << entries << endl;
  cout << "Associativity: " << assoc << endl;
  cout << "Block size: " << block_size << " word(s)" << endl;
  cout << "Input File Name: " << input_filename << endl;

  ifstream input;
  input.open(input_filename);

  if (!input.is_open()) {
    cerr << "Could not open input file " << input_filename << ". Exiting ..." << endl;
    exit(0);
  }

  ofstream output;
  string output_filename = "cache_sim_output";
  output.open(output_filename);

  Cache cache(entries, assoc, block_size);

  // go through each address and check hit or miss
  unsigned long addr;
  while (input >> addr) {
    if (cache.hit(addr)) {
      output << addr << " : HIT" << endl;
    } else {
      string miss_type = cache.classify_miss(addr);
      output << addr << " : MISS (" << miss_type << ")" << endl;
      cache.update(addr);
    }
  }

  input.close();
  output.close();

  cout << "Simulation complete. Results written to " << output_filename << endl;

  return 0;
}
