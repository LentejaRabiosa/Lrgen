#include<iostream>
#include<stdexcept>
#include<memory>
#include<string>
#include<sstream>
#include<vector>
#include<stack>
#include<queue>
#include<unordered_map>
#include<unordered_set>

// Stores symbols.
// Terminals first.
struct Symbols {
    std::vector<std::unique_ptr<std::string>> symbols;
    std::unordered_map<std::string_view, size_t> index;
    size_t terminals = 0;
};

// Intern a terminal symbol.
// It will throw an error if you try to insert a terminal after a non-terminal.
const size_t intern_terminal(Symbols& symbols, const std::string& name) {
    if (symbols.terminals != symbols.symbols.size())
        throw std::logic_error("Invalid terminal after nonterminal");

    auto it = symbols.index.find(name);
    if (it != symbols.index.end())
        return it->second;

    symbols.symbols.push_back(std::make_unique<std::string>(name));
    size_t id = symbols.symbols.size() - 1;
    symbols.index[std::string_view(*symbols.symbols.back())] = id;
    symbols.terminals++;
    return id;
}

// Intern a non-terminal symbol.
const size_t intern_nonterminal(Symbols& symbols, const std::string& name) {
    auto it = symbols.index.find(name);
    if (it != symbols.index.end()) return it->second;

    symbols.symbols.push_back(std::make_unique<std::string>(name));
    size_t id = symbols.symbols.size() - 1;
    symbols.index[std::string_view(*symbols.symbols.back())] = id;
    return id;
}

struct Rule {
    const size_t lhs;
    const std::vector<size_t> rhs;
};

// Important data of every LHS (non-terminal).
struct RuleData {
    std::vector<size_t> index;
    std::vector<size_t> dependencies;
    bool nullable = false;
};

// Stores rules.
// This rules depend on symbols.
// TODO: should separate 'data' and 'first' to other struct to ensure 'rules' is
// const.
struct Rules {
    const Symbols& symbols;
    std::vector<Rule> rules;
    std::vector<RuleData> data;
    std::vector<std::vector<size_t>> first;
};

void calculate_first(Rules& rules) {
    for (size_t terminal = 0; terminal < rules.symbols.terminals; terminal++)
        rules.first[terminal] = { terminal };

    std::queue<size_t> queue;
    for (size_t nonterminal = rules.symbols.terminals; nonterminal < rules.symbols.symbols.size(); nonterminal++)
        queue.push(nonterminal);

    while (!queue.empty()) {
        size_t nonterminal_lhs = queue.front() - rules.symbols.terminals;
        queue.pop();

        for (size_t rule_id : rules.data[nonterminal_lhs].index) {
            auto& first = rules.first[nonterminal_lhs];
            for (size_t symbol : rules.rules[rule_id].rhs) {
                // TODO
            }
        }
    }
}

// Returns a string: "symbol(ID)".
std::string symbol_text(const Symbols& symbols, size_t symbol) {
    if (symbol == SIZE_MAX)
        return "{start}";

    std::stringstream stream;
    stream << *symbols.symbols[symbol] << "(" << symbol << ")";
    return stream.str();
}

// Prints out all symbols.
void log_symbols(const Symbols& symbols) {
    std::stringstream stream;
    stream << std::endl << "<< SYMBOLS >>" << std::endl;

    stream << "Terminals:" << std::endl;
    for (size_t symbol = 0; symbol < symbols.terminals; symbol++) {
        stream << " " << symbol_text(symbols, symbol) << std::endl;
    }

    stream << "Nonterminals:" << std::endl;
    for (size_t symbol = symbols.terminals; symbol < symbols.symbols.size(); symbol++) {
        stream << " " << symbol_text(symbols, symbol) << std::endl;
    }

    std::cout << stream.str();
}

// Prints out all rules.
void log_rules(const Rules& rules) {
    std::stringstream stream;
    stream << std::endl << "<< RULES >>" << std::endl;

    for (size_t rule_id = 0; rule_id < rules.rules.size(); rule_id++) {
        const Rule& rule = rules.rules[rule_id];
        stream << rule_id << ": " << symbol_text(rules.symbols, rule.lhs) << " ->";
        for (size_t symbol : rule.rhs) {
            stream << " " << symbol_text(rules.symbols, symbol);
        }
        stream << std::endl;
    }

    std::cout << stream.str();
}

// Creates rules
Rules create_rules(const Symbols& symbols, size_t start_symbol) {
    if (start_symbol < symbols.terminals) throw std::logic_error("Bad start symbol");

    Rules rules = { symbols };
    rules.data.resize(symbols.symbols.size() - symbols.terminals);
    rules.first.resize(symbols.symbols.size());

    // The start rule ('S -> S) has no real LHS.
    // The SIZE_MAX is used as it's LHS.
    // It's very unlikely to have SIZE_MAX symbols.
    Rule start_rule = { SIZE_MAX, { start_symbol } };
    rules.rules.push_back(start_rule);

    // Not even necessary to add the start rule to the index.
    // The index is only used to get rules by LHS.

    return rules;
}

bool is_nullable(const Rules& rules, size_t symbol) {
    // A terminal means no nullable.
    if (symbol < rules.symbols.terminals) {
        return false;
    }

    // It is nonterminal.
    // Check if it is nullable.
    // If not, the LSH is no nullable
    if (!rules.data[symbol - rules.symbols.terminals].nullable) {
        return false;
    }

    return true;
}

void complete_nullable_rules(Rules& rules) {
    std::queue<size_t> queue;

    for (size_t nonterminal_lhs = 0; nonterminal_lhs < rules.data.size(); nonterminal_lhs++)
        if (rules.data[nonterminal_lhs].nullable)
            queue.push(nonterminal_lhs);

    while (!queue.empty()) {
        size_t nonterminal_lhs = queue.front();
        queue.pop();

        for (size_t rule_id : rules.data[nonterminal_lhs].dependencies) {
            const size_t lhs = rules.rules[rule_id].lhs - rules.symbols.terminals;
            const auto& rhs = rules.rules[rule_id].rhs;
            bool all_nullable = true;

            for (size_t symbol : rhs)
                is_nullable(rules, symbol);

            bool& nullable = rules.data[lhs].nullable;
            if (all_nullable && !nullable) {
                nullable = true;
                queue.push(lhs);
            }
        }
    }
}

size_t intern_rule(Rules& rules, size_t lhs, std::vector<size_t> rhs) {
    if (lhs < rules.symbols.terminals)
        throw std::logic_error("Invalid LHS for rule");

    size_t nonterminal_lhs = lhs - rules.symbols.terminals;
    RuleData& data = rules.data.at(nonterminal_lhs);

    for (size_t index : data.index)
        if (rhs == rules.rules[index].rhs)
            return index;

    size_t index = rules.rules.size();

    // Resolve dependencies
    for (const size_t symbol : rhs) {
        if (symbol < rules.symbols.terminals) continue;
        // this can tell the rules where the symbol appears
        // TODO: sort and search for an existig dependencie
        rules.data[symbol - rules.symbols.terminals].dependencies.push_back(index);
    }

    // is it nullable?
    if (rhs.empty()) data.nullable = true;

    // insert the new rule
    rules.rules.emplace_back(Rule { lhs, std::move(rhs) });

    // the rule_id can be found by it's LHS
    data.index.push_back(index);

    return index;
}

struct Item {
    const size_t rule_id;
    size_t position;
    size_t lookahead;

    bool operator==(const Item& other) const noexcept {
        return rule_id == other.rule_id
            && position == other.position
            && lookahead == other.lookahead;
    }
};

struct ItemHash {
    size_t operator()(const Item& item) const noexcept {
        size_t hash = std::hash<size_t>{}(item.rule_id);
        hash ^= std::hash<size_t>{}(item.position) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        hash ^= std::hash<size_t>{}(item.lookahead) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        return hash;
    }
};

struct State {
    std::unordered_set<Item, ItemHash> items;
};

// Closes a given state using some rules.
// Closing a state involves creating all missing items for an incomplete state.
void close_state(const Rules& rules, State& state) {
    std::stack<Item> stack;
    for (const Item& item : state.items) stack.push(item);

    while (!stack.empty()) {
        Item item = stack.top();
        stack.pop();

        const size_t symbol_id = rules.rules.at(item.rule_id).rhs[item.position];
        if (symbol_id < rules.symbols.terminals) continue;

        for (const size_t rule_id : rules.data[symbol_id - rules.symbols.terminals].index) {
            // TODO: lookahead
        }
    }
}

struct StateHash {
    size_t operator()(const std::shared_ptr<State> state) const noexcept {
        static ItemHash item_hash;
        size_t hash = 0;
        for (const auto& item : state->items) {
            hash ^= item_hash(item) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        }
        return hash;
    }
};

void build(const Rules& rules) {
    // States must live in the heap
    std::vector<std::shared_ptr<State>> states;
    std::unordered_map<std::shared_ptr<State>, size_t, StateHash> index;
    std::stack<std::shared_ptr<State>> stack;

    {
        Item first_item = { 0, 0, SIZE_MAX }; // The $ symbol will be temporarily SIZE_MAX too
        std::shared_ptr<State> first_state = std::make_shared<State>();
        first_state->items.insert(first_item);
        stack.push(first_state);
    }

    // 1. Pop a state
    // 2. Close it
    // 3. Insert it
    while (!stack.empty()) {
        const std::shared_ptr<State> state_to_close = stack.top();
        stack.pop();

        close_state(rules, *state_to_close);
        if (index.contains(state_to_close)) {
            index[state_to_close] = states.size();
            states.push_back(state_to_close);
        }
    }
}

int main() {
    std::cout << "Lrgen" << std::endl;

    Symbols symbols;
    const size_t number = intern_terminal(symbols, "number");
    const size_t plus = intern_terminal(symbols, "plus");
    const size_t EXPRESSION = intern_nonterminal(symbols, "EXPRESSION");
    const size_t TERM = intern_nonterminal(symbols, "TERM");

    Rules rules = create_rules(symbols, EXPRESSION);
    intern_rule(rules, EXPRESSION, { EXPRESSION, plus, TERM });
    intern_rule(rules, EXPRESSION, { TERM });
    intern_rule(rules, TERM, { number });

    log_symbols(symbols);
    log_rules(rules);
    complete_nullable_rules(rules);

    build(rules);

    return 0;
}
