package main

import (
	"bufio"
	"errors"
	"fmt"
	"os"
	"sort"
	"strconv"
	"strings"
	"time"
)

func splitWords(input string) ([]string, error) {
	var words []string
	for i := 0; i < len(input); {
		for i < len(input) && (input[i] == ' ' || input[i] == '\t' || input[i] == '\r' || input[i] == '\n') {
			i++
		}
		if i >= len(input) {
			break
		}
		var b strings.Builder
		if input[i] == '"' {
			i++
			closed := false
			for i < len(input) {
				c := input[i]
				i++
				if c == '\\' && i < len(input) {
					b.WriteByte(input[i])
					i++
				} else if c == '"' {
					closed = true
					break
				} else {
					b.WriteByte(c)
				}
			}
			if !closed {
				return nil, errors.New("Unterminated quoted string")
			}
		} else {
			for i < len(input) && input[i] != ' ' && input[i] != '\t' && input[i] != '\r' && input[i] != '\n' {
				b.WriteByte(input[i])
				i++
			}
		}
		words = append(words, b.String())
	}
	return words, nil
}

func quote(value string) string {
	value = strings.ReplaceAll(value, "\\", "\\\\")
	value = strings.ReplaceAll(value, "\"", "\\\"")
	return "\"" + value + "\""
}

func loadData(fileName string, sets map[string]*Set, arrays map[string]*DynamicArray, routeTables map[string]*RouteHashTable) (*LRUCache, error) {
	f, err := os.Open(fileName)
	if err != nil {
		if os.IsNotExist(err) {
			return nil, nil
		}
		return nil, err
	}
	defer f.Close()
	var cache *LRUCache
	scanner := bufio.NewScanner(f)
	scanner.Buffer(make([]byte, 4096), 4*1024*1024)
	lineNo := 0
	for scanner.Scan() {
		lineNo++
		line := strings.TrimSpace(scanner.Text())
		if line == "" {
			continue
		}
		fields, parseErr := splitWords(line)
		if parseErr != nil {
			return nil, fmt.Errorf("Invalid data on line %d: %w", lineNo, parseErr)
		}
		if len(fields) == 0 {
			continue
		}
		switch fields[0] {
		case "SET":
			if len(fields) < 3 {
				return nil, fmt.Errorf("Invalid set data on line %d", lineNo)
			}
			count, e := strconv.Atoi(fields[2])
			if e != nil || count < 0 || len(fields) != 3+count {
				return nil, fmt.Errorf("Invalid set data on line %d", lineNo)
			}
			s := NewSet(fields[1])
			for _, v := range fields[3:] {
				s.Add(v)
			}
			sets[s.name] = s
		case "ARRAY":
			if len(fields) < 3 {
				return nil, fmt.Errorf("Invalid array data on line %d", lineNo)
			}
			count, e := strconv.Atoi(fields[2])
			if e != nil || count < 0 || len(fields) != 3+count {
				return nil, fmt.Errorf("Invalid array data on line %d", lineNo)
			}
			a := NewDynamicArray(fields[1])
			for _, v := range fields[3:] {
				a.Add(v)
			}
			arrays[a.name] = a
		case "LRU":
			if len(fields) < 3 {
				return nil, fmt.Errorf("Invalid LRU cache data on line %d", lineNo)
			}
			capacity, e1 := strconv.Atoi(fields[1])
			count, e2 := strconv.Atoi(fields[2])
			if e1 != nil || e2 != nil || capacity <= 0 || count < 0 || count > capacity || len(fields) != 3+2*count {
				return nil, fmt.Errorf("Invalid LRU cache data on line %d", lineNo)
			}
			cache = NewLRUCache(capacity)
			for i := 0; i < count; i++ {
				key, e1 := strconv.ParseInt(fields[3+2*i], 10, 64)
				value, e2 := strconv.ParseInt(fields[4+2*i], 10, 64)
				if e1 != nil || e2 != nil {
					return nil, fmt.Errorf("Invalid LRU cache entry on line %d", lineNo)
				}
				if _, exists := cache.index[key]; exists {
					return nil, fmt.Errorf("Duplicate key in LRU cache data")
				}
				n := &lruNode{key: key, value: value}
				cache.appendBack(n)
				cache.index[key] = n
			}
		case "ROUTE":
			if len(fields) != 5 {
				return nil, fmt.Errorf("Invalid route data in file")
			}
			method, e := parseHashMethod(fields[1])
			if e != nil {
				return nil, e
			}
			delay, e := strconv.ParseInt(fields[4], 10, 64)
			if e != nil || delay < 0 {
				return nil, errors.New("Invalid route data in file")
			}
			key := method.String()
			if routeTables[key] == nil {
				routeTables[key] = NewRouteHashTable(method)
			}
			if e := routeTables[key].AddOrUpdate(fields[2], fields[3], delay); e != nil {
				return nil, e
			}
		default:
			// Unknown record types are ignored, matching the original project's loader.
		}
	}
	if err := scanner.Err(); err != nil {
		return nil, err
	}
	return cache, nil
}

func saveData(fileName string, sets map[string]*Set, arrays map[string]*DynamicArray, routeTables map[string]*RouteHashTable, cache *LRUCache) error {
	f, err := os.Create(fileName)
	if err != nil {
		return errors.New("Cannot save file")
	}
	w := bufio.NewWriter(f)
	setNames := make([]string, 0, len(sets))
	for name := range sets {
		setNames = append(setNames, name)
	}
	sort.Strings(setNames)
	for _, name := range setNames {
		s := sets[name]
		values := s.Values()
		if _, err = fmt.Fprintf(w, "SET %s %d", quote(name), len(values)); err != nil {
			f.Close()
			return err
		}
		for _, v := range values {
			if _, err = fmt.Fprintf(w, " %s", quote(v)); err != nil {
				f.Close()
				return err
			}
		}
		if _, err = fmt.Fprintln(w); err != nil {
			f.Close()
			return err
		}
	}
	arrayNames := make([]string, 0, len(arrays))
	for name := range arrays {
		arrayNames = append(arrayNames, name)
	}
	sort.Strings(arrayNames)
	for _, name := range arrayNames {
		values := arrays[name].Values()
		if _, err = fmt.Fprintf(w, "ARRAY %s %d", quote(name), len(values)); err != nil {
			f.Close()
			return err
		}
		for _, v := range values {
			if _, err = fmt.Fprintf(w, " %s", quote(v)); err != nil {
				f.Close()
				return err
			}
		}
		if _, err = fmt.Fprintln(w); err != nil {
			f.Close()
			return err
		}
	}
	if cache != nil {
		entries := cache.Entries()
		if _, err = fmt.Fprintf(w, "LRU %d %d", cache.capacity, len(entries)); err != nil {
			f.Close()
			return err
		}
		for _, entry := range entries {
			if _, err = fmt.Fprintf(w, " %d %d", entry[0], entry[1]); err != nil {
				f.Close()
				return err
			}
		}
		if _, err = fmt.Fprintln(w); err != nil {
			f.Close()
			return err
		}
	}
	methodNames := make([]string, 0, len(routeTables))
	for name := range routeTables {
		methodNames = append(methodNames, name)
	}
	sort.Strings(methodNames)
	for _, method := range methodNames {
		for _, r := range routeTables[method].Routes() {
			if _, err = fmt.Fprintf(w, "ROUTE %s %s %s %d\n", method, quote(r.From), quote(r.To), r.Delay); err != nil {
				f.Close()
				return err
			}
		}
	}
	if err = w.Flush(); err != nil {
		f.Close()
		return err
	}
	return f.Close()
}

func printHelp() {
	fmt.Println("Commands:")
	fmt.Println("  EXPR <expression>       Evaluate +, -, *, parentheses")
	fmt.Println("  SETADD <name> <value>   Add an element to a set")
	fmt.Println("  SETDEL <name> <value>   Remove an element from a set")
	fmt.Println("  SET_AT <name> <value>   Check whether an element exists")
	fmt.Println("  PRINT <name>            Print a set")
	fmt.Println("  SETPART <name> <sum>    Partition a natural-number set")
	fmt.Println("  ARRADD <name> <value>   Append a value to an array")
	fmt.Println("  ARRDEL <name> <index>   Delete an array element by index")
	fmt.Println("  ARRPRINT <name>         Print an array")
	fmt.Println("  ARRSUB <name>           Print all distinct subsets")
	fmt.Println("  TREEBRANCH <numbers> 0  Print BST vertices with two children")
	fmt.Println("  ROUTEADD <method> <from> <to> <delay>  Add a route")
	fmt.Println("  ROUTEUPDATE <method> <from> <to> <delay>  Update route delay")
	fmt.Println("  ROUTESET <method> <from> <to> <delay>  Add or update a route")
	fmt.Println("  ROUTEDEL <method> <from> <to>  Delete a route")
	fmt.Println("  ROUTE <method> <start> <finish>  Find minimum-delay path")
	fmt.Println("  HASHBENCH <count>       Compare linear and double hashing")
	fmt.Println("  LRUINIT <capacity>      Create/reset an LRU cache")
	fmt.Println("  SET <key> <value>       Insert/update a cache entry")
	fmt.Println("  GET <key>               Get a value and mark key as recently used")
	fmt.Println("  LRUPRINT                Show cache from most to least recently used")
	fmt.Println("  HELP                    Show this help")
}

func requireCount(args []string, count int, usage string) error {
	if len(args) != count {
		return fmt.Errorf("Usage: %s", usage)
	}
	return nil
}
func parsePositiveBounded(text string, max int) (int, error) {
	v, err := strconv.ParseUint(text, 10, 64)
	if err != nil || v == 0 || v > uint64(max) {
		return 0, fmt.Errorf("value must be between 1 and %d", max)
	}
	return int(v), nil
}
func parseDelay(text string) (int64, error) {
	v, err := strconv.ParseInt(text, 10, 64)
	if err != nil || v < 0 {
		return 0, errors.New("Delay must be a non-negative integer")
	}
	return v, nil
}
func parseInt64(text string) (int64, error) {
	v, err := strconv.ParseInt(text, 10, 64)
	if err != nil {
		return 0, err
	}
	return v, nil
}
func joinSubset(values []string) string { return "{" + strings.Join(values, ", ") + "}" }

func execute(fileName, query string) int {
	if _, err := os.Stat(fileName); err != nil && os.IsNotExist(err) {
		fmt.Println("Error: File not found")
	}
	sets := make(map[string]*Set)
	arrays := make(map[string]*DynamicArray)
	routeTables := make(map[string]*RouteHashTable)
	cache, err := loadData(fileName, sets, arrays, routeTables)
	if err != nil {
		fmt.Printf("ERROR: %v\n", err)
		return 1
	}

	trimmed := strings.TrimLeft(query, " \t\r\n")
	firstSpace := strings.IndexAny(trimmed, " \t\r\n")
	command, rest := trimmed, ""
	if firstSpace >= 0 {
		command = trimmed[:firstSpace]
		rest = strings.TrimLeft(trimmed[firstSpace+1:], " \t\r\n")
	}
	var commandErr error

	switch command {
	case "HELP":
		printHelp()
	case "EXPR":
		if rest == "" {
			commandErr = errors.New("Expression is empty")
			break
		}
		var result int64
		result, commandErr = evaluateExpression(rest)
		if commandErr == nil {
			fmt.Println(result)
		}
	case "SETADD", "SETDEL", "SET_AT":
		var args []string
		args, commandErr = splitWords(rest)
		if commandErr != nil {
			break
		}
		if commandErr = requireCount(args, 2, command+" <name> <value>"); commandErr != nil {
			break
		}
		s := sets[args[0]]
		if command == "SETADD" && s == nil {
			s = NewSet(args[0])
			sets[args[0]] = s
		}
		if s == nil {
			fmt.Println("FALSE")
			break
		}
		result := false
		switch command {
		case "SETADD":
			result = s.Add(args[1])
		case "SETDEL":
			result = s.Remove(args[1])
		case "SET_AT":
			result = s.Contains(args[1])
		}
		if result {
			fmt.Println("TRUE")
		} else {
			fmt.Println("FALSE")
		}
	case "SETPART":
		var args []string
		args, commandErr = splitWords(rest)
		if commandErr != nil {
			break
		}
		if commandErr = requireCount(args, 2, "SETPART <name> <target_sum>"); commandErr != nil {
			break
		}
		s := sets[args[0]]
		if s == nil {
			fmt.Println("ERROR: Set not found")
			break
		}
		var parts [][]string
		var partitionError string
		parts, partitionError = partitionSet(s, args[1])
		if partitionError != "" {
			fmt.Printf("ERROR: %s\n", partitionError)
			break
		}
		for i, part := range parts {
			fmt.Printf("Subset %d (sum = %s): %s\n", i+1, args[1], joinSubset(part))
		}
	case "PRINT":
		var args []string
		args, commandErr = splitWords(rest)
		if commandErr != nil {
			break
		}
		if commandErr = requireCount(args, 1, "PRINT <name>"); commandErr != nil {
			break
		}
		if s := sets[args[0]]; s == nil {
			fmt.Println("ERROR")
		} else {
			fmt.Println(s.Print())
		}
	case "ARRADD", "ARRDEL":
		var args []string
		args, commandErr = splitWords(rest)
		if commandErr != nil {
			break
		}
		if commandErr = requireCount(args, 2, command+" <name> <value_or_index>"); commandErr != nil {
			break
		}
		a := arrays[args[0]]
		if command == "ARRADD" && a == nil {
			a = NewDynamicArray(args[0])
			arrays[args[0]] = a
		}
		if a == nil {
			fmt.Println("ERROR: Array not found")
			break
		}
		if command == "ARRADD" {
			a.Add(args[1])
			fmt.Println("TRUE")
		} else {
			idx, e := strconv.ParseUint(args[1], 10, 64)
			if e != nil || idx > uint64(^uint(0)>>1) {
				commandErr = errors.New("Index must be a non-negative integer")
				break
			}
			commandErr = a.RemoveAt(int(idx))
			if commandErr == nil {
				fmt.Println("TRUE")
			}
		}
	case "ARRPRINT", "ARRSUB":
		var args []string
		args, commandErr = splitWords(rest)
		if commandErr != nil {
			break
		}
		if commandErr = requireCount(args, 1, command+" <name>"); commandErr != nil {
			break
		}
		a := arrays[args[0]]
		if a == nil {
			fmt.Println("ERROR: Array not found")
			break
		}
		if command == "ARRPRINT" {
			fmt.Println(a.Print())
		} else {
			subsets := a.AllSubsets()
			rendered := make([]string, 0, len(subsets))
			for _, s := range subsets {
				rendered = append(rendered, joinSubset(s))
			}
			fmt.Printf("[%s]\n", strings.Join(rendered, ", "))
		}
	case "TREEBRANCH":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if len(args) == 0 || args[len(args)-1] != "0" {
			commandErr = errors.New("Sequence must end with 0")
			break
		}
		var tree BinarySearchTree
		for i, text := range args {
			v, e := strconv.ParseInt(text, 10, 64)
			if e != nil {
				commandErr = errors.New("Sequence must contain only integers")
				break
			}
			if v < mathMinInt32 || v > mathMaxInt32 {
				commandErr = errors.New("Sequence contains an invalid integer")
				break
			}
			if v == 0 {
				if i != len(args)-1 {
					commandErr = errors.New("Zero must be the last element of the sequence")
				}
				break
			}
			tree.Insert(int(v))
		}
		if commandErr != nil {
			break
		}
		branches := tree.VerticesWithTwoChildren()
		if len(branches) == 0 {
			fmt.Println("No vertices with two children")
		} else {
			parts := make([]string, len(branches))
			for i, v := range branches {
				parts[i] = strconv.Itoa(v)
			}
			fmt.Println(strings.Join(parts, " "))
		}
	case "ROUTEADD", "ROUTEUPDATE", "ROUTESET":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if commandErr = requireCount(args, 4, command+" <LINEAR|DOUBLE> <from> <to> <delay>"); commandErr != nil {
			break
		}
		method, e := parseHashMethod(args[0])
		if e != nil {
			commandErr = e
			break
		}
		delay, e := parseDelay(args[3])
		if e != nil {
			commandErr = e
			break
		}
		key := method.String()
		table := routeTables[key]
		if table == nil {
			table = NewRouteHashTable(method)
			routeTables[key] = table
		}
		result := false
		switch command {
		case "ROUTEADD":
			result, commandErr = table.Add(args[1], args[2], delay)
		case "ROUTEUPDATE":
			result = table.Update(args[1], args[2], delay)
		case "ROUTESET":
			commandErr = table.AddOrUpdate(args[1], args[2], delay)
			result = true
		}
		if commandErr == nil {
			if result {
				fmt.Println("TRUE")
			} else {
				fmt.Println("FALSE")
			}
		}
	case "ROUTEDEL":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if commandErr = requireCount(args, 3, "ROUTEDEL <LINEAR|DOUBLE> <from> <to>"); commandErr != nil {
			break
		}
		method, e := parseHashMethod(args[0])
		if e != nil {
			commandErr = e
			break
		}
		table := routeTables[method.String()]
		result := table != nil && table.Remove(args[1], args[2])
		if result {
			fmt.Println("TRUE")
		} else {
			fmt.Println("FALSE")
		}
	case "ROUTE":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if commandErr = requireCount(args, 3, "ROUTE <LINEAR|DOUBLE> <start> <finish>"); commandErr != nil {
			break
		}
		method, e := parseHashMethod(args[0])
		if e != nil {
			commandErr = e
			break
		}
		table := routeTables[method.String()]
		if table == nil {
			fmt.Println("ERROR: No routes are stored for this hash method")
			break
		}
		result := table.ShortestPath(args[1], args[2])
		if !result.Reachable {
			fmt.Println("ERROR: Route does not exist")
		} else {
			fmt.Printf("Minimal delay = %d\nRoute: %s\n", result.Delay, strings.Join(result.Path, " -> "))
		}
	case "LRUINIT":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if commandErr = requireCount(args, 1, "LRUINIT <capacity>"); commandErr != nil {
			break
		}
		capacity, e := parsePositiveBounded(args[0], 1_000_000)
		if e != nil {
			commandErr = errors.New("capacity must be between 1 and 1000000")
			break
		}
		cache = NewLRUCache(capacity)
		fmt.Printf("LRU cache initialized (capacity=%d)\n", capacity)
	case "SET", "GET":
		if cache == nil {
			commandErr = errors.New("LRU cache is not initialized. Use LRUINIT <capacity>")
			break
		}
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if command == "SET" {
			if commandErr = requireCount(args, 2, "SET <key> <value>"); commandErr != nil {
				break
			}
			key, e1 := parseInt64(args[0])
			value, e2 := parseInt64(args[1])
			if e1 != nil || e2 != nil {
				commandErr = errors.New("Invalid integer key or value")
				break
			}
			cache.Set(key, value)
			fmt.Println("OK")
		} else {
			if commandErr = requireCount(args, 1, "GET <key>"); commandErr != nil {
				break
			}
			key, e := parseInt64(args[0])
			if e != nil {
				commandErr = e
				break
			}
			fmt.Println(cache.Get(key))
		}
	case "LRUPRINT":
		if rest != "" {
			commandErr = errors.New("Usage: LRUPRINT")
			break
		}
		if cache == nil {
			commandErr = errors.New("LRU cache is not initialized. Use LRUINIT <capacity>")
			break
		}
		fmt.Println(cache.Print())
	case "HASHBENCH":
		args, e := splitWords(rest)
		if e != nil {
			commandErr = e
			break
		}
		if commandErr = requireCount(args, 1, "HASHBENCH <count>"); commandErr != nil {
			break
		}
		count, e := parsePositiveBounded(args[0], 1_000_000)
		if e != nil {
			commandErr = errors.New("count must be between 1 and 1000000")
			break
		}
		for _, method := range []HashMethod{HashLinear, HashDouble} {
			benchmark := NewRouteHashTable(method)
			started := time.Now()
			for i := 0; i < count; i++ {
				_, e := benchmark.Add(fmt.Sprintf("server%d", i), fmt.Sprintf("server%d", i+1), int64(i%31+1))
				if e != nil {
					commandErr = e
					break
				}
			}
			elapsed := time.Since(started).Microseconds()
			fmt.Printf("%s: entries=%d, capacity=%d, average_probes=%.3f, time_us=%d\n", method.String(), benchmark.size, len(benchmark.slots), benchmark.AverageProbes(), elapsed)
			if commandErr != nil {
				break
			}
		}
	default:
		commandErr = errors.New("Unknown command. Type HELP")
	}

	if commandErr != nil {
		fmt.Printf("ERROR: %v\n", commandErr)
		return 1
	}
	if err := saveData(fileName, sets, arrays, routeTables, cache); err != nil {
		fmt.Printf("ERROR: %v\n", err)
		return 1
	}
	fmt.Printf("Saved to %s\n", fileName)
	return 0
}

const (
	mathMinInt32 = -1 << 31
	mathMaxInt32 = 1<<31 - 1
)

func main() {
	fileName, query := "", ""
	args := os.Args[1:]
	for i := 0; i < len(args); i++ {
		switch args[i] {
		case "--file":
			if i+1 >= len(args) {
				fmt.Println("Usage: ./laba2 --file <path> --query \"<command>\"")
				os.Exit(1)
			}
			i++
			fileName = args[i]
		case "--query":
			if i+1 >= len(args) {
				fmt.Println("Usage: ./laba2 --file <path> --query \"<command>\"")
				os.Exit(1)
			}
			i++
			query = args[i]
		default:
			fmt.Println("Usage: ./laba2 --file <path> --query \"<command>\"")
			os.Exit(1)
		}
	}
	if fileName == "" || query == "" {
		fmt.Println("Usage: ./laba2 --file <path> --query \"<command>\"")
		os.Exit(1)
	}
	os.Exit(execute(fileName, query))
}
