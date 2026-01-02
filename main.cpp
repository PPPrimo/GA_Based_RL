#include <math.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <stack>
#include <vector>

#include "cartCentering.h"

using namespace std;

// return a double unifomrly sampled in (0,1)
double randDouble(mt19937& rng) {
  return std::uniform_real_distribution<>{0, 1}(rng);
}
// return uniformly sampled 0 or 1
bool randChoice(mt19937& rng) {
  return std::uniform_int_distribution<>{0, 1}(rng);
}
// return a random integer uniformly sampled in (min, max)
int randInt(mt19937& rng, const int& min, const int& max) {
  return std::uniform_int_distribution<>{min, max}(rng);
}

// return true if op is a suported operation, otherwise return false
bool isOp(string op) {
  if (op == "+")
    return true;
  else if (op == "-")
    return true;
  else if (op == "*")
    return true;
  else if (op == "/")
    return true;
  else if (op == ">")
    return true;
  else if (op == "abs")
    return true;
  else
    return false;
}

int arity(string op) {
  if (op == "abs")
    return 1;
  else
    return 2;
}

typedef string Elem;

class LinkedBinaryTree {
 public:
  struct Node {
    Elem elt;
    string name;
    Node* par;
    Node* left;
    Node* right;
    Node() : elt(), par(NULL), name(""), left(NULL), right(NULL) {}
    int depth() {
      if (par == NULL) return 0;
      return par->depth() + 1;
    }
  };
  class Position {
   private:
    Node* v;

   public:
    Position(Node* _v = NULL) : v(_v) {}
    Elem& operator*() { return v->elt; }
    Position left() const { return Position(v->left); }
    void setLeft(Node* n) { v->left = n; }
    Position right() const { return Position(v->right); }
    void setRight(Node* n) { v->right = n; }
    Position parent() const  // get parent
    {
      return Position(v->par);
    }
    bool isRoot() const  // root of the tree?
    {
      return v->par == NULL;
    }
    bool isExternal() const  // an external node?
    {
      return v->left == NULL && v->right == NULL;
    }
    friend class LinkedBinaryTree;  // give tree access
  };
  typedef vector<Position> PositionList;

 public:
  LinkedBinaryTree() : _root(NULL), score(0), steps(0), generation(0) {}

  // copy constructor
  LinkedBinaryTree(const LinkedBinaryTree& t) {
    _root = copyPreOrder(t.root());
    score = t.getScore();
    steps = t.getSteps();
    generation = t.getGeneration();
  }

  // copy assignment operator
  LinkedBinaryTree& operator=(const LinkedBinaryTree& t) {
    if (this != &t) {
      // if tree already contains data, delete it
      if (_root != NULL) {
        PositionList pl = positions();
        for (auto& p : pl) delete p.v;
      }
      _root = copyPreOrder(t.root());
      score = t.getScore();
      steps = t.getSteps();
      generation = t.getGeneration();
    }
    return *this;
  }

  // destructor
  ~LinkedBinaryTree() {
    if (_root != NULL) {
      PositionList pl = positions();
      for (auto& p : pl) delete p.v;
    }
  }

  int size() const { return size(_root); }
  int size(Node* root) const;
  int depth() const;
  bool empty() const { return size() == 0; };
  Node* root() const { return _root; }
  PositionList positions() const;
  void addRoot() { _root = new Node; }
  void addRoot(Elem e) {
    _root = new Node;
    _root->elt = e;
  }
  void nameRoot(string name) { _root->name = name; }
  void addLeftChild(const Position& p, const Node* n);
  void addLeftChild(const Position& p);
  void addRightChild(const Position& p, const Node* n);
  void addRightChild(const Position& p);
  void printExpression() { printExpression(_root); }
  void printExpression(Node* v);
  double evaluateExpression(double a, double b) {
    return evaluateExpression(Position(_root), a, b);
  };
  double evaluateExpression(const Position& p, double a, double b);
  long getGeneration() const { return generation; }
  void setGeneration(int g) { generation = g; }
  double getScore() const { return score; }
  void setScore(double s) { score = s; }
  double getSteps() const { return steps; }
  void setSteps(double s) { steps = s; }
  void randomExpressionTree(Node* p, const int& maxDepth, mt19937& rng);
  void randomExpressionTree(const int& maxDepth, mt19937& rng) {
    randomExpressionTree(_root, maxDepth, rng);
  }
  void deleteSubtreeMutator(mt19937& rng);
  void addSubtreeMutator(mt19937& rng, const int maxDepth);
  void crossover (mt19937& rng,LinkedBinaryTree &tree);

 protected:                                        // local utilities
  void preorder(Node* v, PositionList& pl) const;  // preorder utility
  Node* copyPreOrder(const Node* root);
  double score;     // mean reward over 20 episodes
  double steps;     // mean steps-per-episode over 20 episodes
  long generation;  // which generation was tree "born"
 private:
  Node* _root;  // pointer to the root
};

// add the tree rooted at node child as this tree's left child
void LinkedBinaryTree::addLeftChild(const Position& p, const Node* child) {
  Node* v = p.v;
  v->left = copyPreOrder(child);  // deep copy child
  v->left->par = v;
}

// add the tree rooted at node child as this tree's right child
void LinkedBinaryTree::addRightChild(const Position& p, const Node* child) {
  Node* v = p.v;
  v->right = copyPreOrder(child);  // deep copy child
  v->right->par = v;
}

void LinkedBinaryTree::addLeftChild(const Position& p) {
  Node* v = p.v;
  v->left = new Node;
  v->left->par = v;
}

void LinkedBinaryTree::addRightChild(const Position& p) {
  Node* v = p.v;
  v->right = new Node;
  v->right->par = v;
}

// return a list of all nodes
LinkedBinaryTree::PositionList LinkedBinaryTree::positions() const {
  PositionList pl;
  preorder(_root, pl);
  return PositionList(pl);
}

void LinkedBinaryTree::preorder(Node* v, PositionList& pl) const {
  pl.push_back(Position(v));
  if (v->left != NULL) preorder(v->left, pl);
  if (v->right != NULL) preorder(v->right, pl);
}

int LinkedBinaryTree::size(Node* v) const {
  int lsize = 0;
  int rsize = 0;
  if (v->left != NULL) lsize = size(v->left);
  if (v->right != NULL) rsize = size(v->right);
  return 1 + lsize + rsize;
}

int LinkedBinaryTree::depth() const {
  PositionList pl = positions();
  int depth = 0;
  for (auto& p : pl) depth = std::max(depth, p.v->depth());
  return depth;
}

LinkedBinaryTree::Node* LinkedBinaryTree::copyPreOrder(const Node* root) {
  if (root == NULL) return NULL;
  Node* nn = new Node;
  nn->elt = root->elt;
  nn->left = copyPreOrder(root->left);
  if (nn->left != NULL) nn->left->par = nn;
  nn->right = copyPreOrder(root->right);
  if (nn->right != NULL) nn->right->par = nn;
  return nn;
}

void LinkedBinaryTree::printExpression(Node* v) {
  if (v == NULL) return;
  
  bool isInternal = v->left != NULL || v->right!=NULL;
  if (isInternal)
  {
    cout<<"( ";
  }
  
  if (arity(v->elt)>1)
  {
    printExpression(v->left);
    cout<<v->elt<<" ";
  }
  else
  {
    cout<<v->elt<<" "<<"( ";
    printExpression(v->left);
    cout<<") ";
  }

  printExpression(v->right);
  if (isInternal)
  {
    cout<<") ";
  }
}

double evalOp(string op, double x, double y = 0) {
  double result;
  if (op == "+")
    result = x + y;
  else if (op == "-")
    result = x - y;
  else if (op == "*")
    result = x * y;
  else if (op == "/") {
    result = x / y;
  } else if (op == ">") {
    result = x > y ? 1 : -1;
  } else if (op == "abs") {
    result = abs(x);
  } else
    result = 0;
  return isnan(result) || !isfinite(result) ? 0 : result;
}

double LinkedBinaryTree::evaluateExpression(const Position& p, double a,
                                            double b) {
  if (!p.isExternal()) {
    auto x = evaluateExpression(p.left(), a, b);
    if (arity(p.v->elt) > 1) {
      auto y = evaluateExpression(p.right(), a, b);
      return evalOp(p.v->elt, x, y);
    } else {
      return evalOp(p.v->elt, x);
    }
  } else {
    if (p.v->elt == "a")
      return a;
    else if (p.v->elt == "b")
      return b;
    else
      return stod(p.v->elt);
  }
}

void LinkedBinaryTree::randomExpressionTree(Node* p, const int& maxDepth, mt19937& rng){
  if (p == NULL) return;
  vector <string> OP = {"+","-","*","/",">","abs"};
  int rand_index;
  int rand_depth_l;
  int rand_depth_r;
  if (maxDepth == 0)
  {
    if (!randChoice(rng))
    {
      p->elt = "a";
    }
    else
    {
      p->elt = "b";
    }
    p->left = NULL;
    p->right = NULL;
  }

  else
  {
    if (maxDepth==1)//the if statement help to reduce the depth generated
    {
      rand_depth_l = 1;
      rand_depth_r = 1;
    }
    else
    {
      rand_depth_l = randInt(rng, 1,(maxDepth-1)); 
      rand_depth_r = randInt(rng, 1,(maxDepth-1)); 
    }
    
    rand_index = randInt(rng, 0, (OP.size()-1));
    p->elt = (OP[rand_index]);
    p->right = NULL;
    if (arity(OP[rand_index])>1)
    {
      p->right = new Node;
      p->right->par = p;
      randomExpressionTree(p->right,(maxDepth-rand_depth_r), rng);
    }
    p->left = new Node;
    p->left->par = p;
    randomExpressionTree(p->left, (maxDepth-rand_depth_l), rng);
  }
}
void LinkedBinaryTree::deleteSubtreeMutator(mt19937& rng){
  PositionList pl = positions();
  PositionList pl_remove;
  for (auto& p:pl)
  {
    if (!(p.isRoot()))
    {
      if (!randChoice(rng))
      {
        continue;
      }
      else
      {
        if (p.v->par->left == p.v)
        {
          p.v->par->left = NULL;
        }
        else if (p.v->par->right == p.v)
        {
          p.v->par->right = NULL;
        }
        preorder(p.v, pl_remove);
        for (auto& p_remove:pl_remove)
        {
          delete p_remove.v;
        }
        break;
      }
    }
    else
    {
      continue;
    }
  }
}

void LinkedBinaryTree::addSubtreeMutator(mt19937& rng, const int maxDepth) {
  LinkedBinaryTree mutator_tree;
  mutator_tree.addRoot();
  int rand_depth = randInt(rng,1,maxDepth);
  mutator_tree.randomExpressionTree(rand_depth, rng);
  PositionList pl = positions();
  for (auto& p:pl)
  {
    if (isOp(p.v->elt))
    {
      if (p.v->left==NULL)
      {
        this->addLeftChild(p, mutator_tree.root());
        break;
      }
      if (arity(p.v->elt)>1)
      {
        if ((p.v->right)==NULL)
        {
          this->addRightChild(p, mutator_tree.root());
          break;
        }
      }
    }
  }
}

bool operator<(const LinkedBinaryTree& x, const LinkedBinaryTree& y) {
  if (abs(x.getScore()-y.getScore()) < 0.01)
    {
      return x.size()>y.size();
    }
    else
    {
      return x.getScore() < y.getScore();
    }
}

LinkedBinaryTree createExpressionTree(string postfix) {
  stack<LinkedBinaryTree> tree_stack;
  stringstream ss(postfix);
  // Split each line into words
  string token;
  while (getline(ss, token, ' ')) {
    LinkedBinaryTree t;
    if (!isOp(token)) {
      t.addRoot(token);
      tree_stack.push(t);
    } else {
      t.addRoot(token);
      if (arity(token) > 1) {
        LinkedBinaryTree r = tree_stack.top();
        tree_stack.pop();
        t.addRightChild(t.root(), r.root());
      }
      LinkedBinaryTree l = tree_stack.top();
      tree_stack.pop();
      t.addLeftChild(t.root(), l.root());
      tree_stack.push(t);
    }
  }
  return tree_stack.top();
}

LinkedBinaryTree createRandExpressionTree(int max_depth, mt19937& rng) {
  // LinkedBinaryTree random_tree;
  // vector <string> OP = {"+","-","*","/",">","abs"};
  // int rand_int;
  // if (max_depth == 0)
  // {
  //   if (!randChoice(rng))
  //   {
  //     random_tree.addRoot("a");
  //   }
  //   else
  //   {
  //     random_tree.addRoot("b");
  //   }
  // }

  // else
  // {
  //   rand_int = randInt(rng, 0, (OP.size()-1));
  //   random_tree.addRoot(OP[rand_int]);
  //   if (arity(OP[rand_int])>1)
  //   {
  //     random_tree.addRightChild(random_tree.root(), createRandExpressionTree((max_depth-1), rng).root());
  //   }
  //   random_tree.addLeftChild(random_tree.root(), createRandExpressionTree((max_depth-1), rng).root());
  // }
  // return random_tree;

  // return createExpressionTree("a b +");
  LinkedBinaryTree random_tree;
  random_tree.addRoot();
  random_tree.randomExpressionTree(max_depth, rng);
  return random_tree;
}

void LinkedBinaryTree::crossover (mt19937& rng, LinkedBinaryTree &tree){
  LinkedBinaryTree temp_tree_this; //saving the nodes from the tree
  LinkedBinaryTree temp_tree;

  PositionList pl_this = positions();
  PositionList pl = tree.positions();

  int rand_index_this = randInt(rng, 1, (pl_this.size()-1)); //generate random index
  int rand_index = randInt(rng, 1, (pl.size()-1));

  Node* temp_node_this = pl_this[rand_index_this].v;
  Node* temp_node = pl[rand_index].v;

  temp_tree_this._root = copyPreOrder(temp_node_this);//store data of the tree
  temp_tree._root = copyPreOrder(temp_node);

  if (temp_node_this->par->left == temp_node_this) //determine which node was deleted
  {
    addLeftChild(temp_node_this->par, temp_tree.root());
  }
  else
  {
    addRightChild(temp_node_this->par, temp_tree.root());
  }

  if (temp_node->par->left == temp_node)
  {
    tree.addLeftChild(temp_node->par, temp_tree_this.root());
  }
  else
  {
    tree.addRightChild(temp_node->par, temp_tree_this.root());
  }

  PositionList temp_list;
  preorder(pl_this[rand_index_this].v, temp_list);
  for (auto& p:temp_list)
  {
    delete p.v;
  }

  temp_list.clear();
  preorder(pl[rand_index].v, temp_list);
  for (auto& p:temp_list)
  {
    delete p.v;
  }
  
}

// evaluate tree t in the cart centering task
void evaluate(mt19937& rng, LinkedBinaryTree& t, const int& num_episode,
              bool animate) {
  cartCentering env;
  double mean_score = 0.0;
  double mean_steps = 0.0;
  for (int i = 0; i < num_episode; i++) {
    double episode_score = 0.0;
    int episode_steps = 0;
    env.reset(rng);
    while (!env.terminal()) {
      int action = t.evaluateExpression(env.getCartXPos(), env.getCartXVel());
      episode_score += env.update(action, animate);
      episode_steps++;
    }
    mean_score += episode_score;
    mean_steps += episode_steps;
  }
  t.setScore(mean_score / num_episode);
  t.setSteps(mean_steps / num_episode);
}


struct LexLessThan
{
  bool operator()(const LinkedBinaryTree tree_A, const LinkedBinaryTree tree_B)
  {
    if (abs(tree_A.getScore()-tree_B.getScore()) < 0.01)
    {
      return tree_A.size()>tree_B.size();
    }
    else
    {
      return tree_A.getScore() < tree_B.getScore();
    }
  }
};


int main() {
  mt19937 rng(42);
  // Experiment parameters
  const int NUM_TREE = 20;
  const int MAX_DEPTH_INITIAL = 1;
  const int MAX_DEPTH = 10;
  const int NUM_EPISODE = 20;
  const int MAX_GENERATIONS = 100;
  const double cross_rate= (0.1); 

  // Create an initial "population" of expression trees
  vector<LinkedBinaryTree> trees;
  for (int i = 0; i < NUM_TREE; i++) {
    LinkedBinaryTree t = createRandExpressionTree(MAX_DEPTH_INITIAL, rng);
    // LinkedBinaryTree t = createExpressionTree("a b +");
    trees.push_back(t);    
  }

  // Genetic Algorithm loop
  LinkedBinaryTree best_tree;
  std::cout << "generation,fitness,steps,size,depth" << std::endl;
  int i=0;
  for (int g = 1; g <= MAX_GENERATIONS; g++) {
    // Fitness evaluation
    for (auto& t : trees) {
      if (t.getGeneration() < g - 1) continue;  // skip if not new
      evaluate(rng, t, NUM_EPISODE, false);
    }
    // sort trees using overloaded "<" op (worst->best)
    std::sort(trees.begin(), trees.end());

    // // sort trees using comparaor class (worst->best)
    std::sort(trees.begin(), trees.end(), LexLessThan());

    // erase worst 50% of trees (first half of vector)
    trees.erase(trees.begin(), trees.begin() + NUM_TREE / 2);
    // Print stats for best tree
    best_tree = trees[trees.size() - 1];
    std::cout << g << ",";
    std::cout << best_tree.getScore() << ",";
    std::cout << best_tree.getSteps() << ",";
    std::cout << best_tree.size() << ",";
    std::cout << best_tree.depth() << std::endl;
    // Selection and mutation
    while (trees.size() < NUM_TREE) {
      // Selected random "parent" tree from survivors
      LinkedBinaryTree parent = trees[randInt(rng, 0, (NUM_TREE / 2) - 1)];
      if (randDouble(rng)<cross_rate)
      {
        parent.crossover(rng, trees[randInt(rng,0, (trees.size()-1))]);
      }
      // Create child tree with copy constructor
      LinkedBinaryTree child(parent);
      child.setGeneration(g);
      // Mutation
      // Delete a randomly selected part of the child's tree
      child.deleteSubtreeMutator(rng);
      // Add a random subtree to the child
      child.addSubtreeMutator(rng, MAX_DEPTH);
      trees.push_back(child);
    }
  }

  // Evaluate best tree with animation
  // const int num_episode = 3;
  // evaluate(rng, best_tree, num_episode, true);

  // Print best tree info
  std::cout << std::endl << "Best tree:" << std::endl;
  best_tree.printExpression();
  std::cout << endl;
  std::cout << "Generation: " << best_tree.getGeneration() << endl;
  std::cout << "Size: " << best_tree.size() << std::endl;
  std::cout << "Depth: " << best_tree.depth() << std::endl;
  std::cout << "Fitness: " << best_tree.getScore() << std::endl << std::endl;

  // LinkedBinaryTree t;
  // t = createRandExpressionTree(3, rng);
  // t.printExpression();
  // cout<<endl;
  // t.deleteSubtreeMutator(rng);
  // t.printExpression();
  // cout<<endl;
  // t.addSubtreeMutator(rng,2);
  // cout<<"t1"<<endl;
  // t.printExpression();
  // cout<<endl;
  
  // LinkedBinaryTree t2;
  // t2 = createRandExpressionTree(3, rng);
  // cout<<"t2"<<endl;
  // t2.printExpression();
  // cout<<endl;
  // t.crossover(rng, t2);
  // cout<<"final"<<endl;
  // t.printExpression();
  // cout<<endl;
  // t2.printExpression();
  // cout<<endl;
}