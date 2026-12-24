package main

import (
	"errors"
	"fmt"
	"math"
	"sort"
	"strconv"
	"strings"
)

// Stack is a linked stack used by the expression evaluator.
type Stack[T any] struct {
	top *stackNode[T]
}

type stackNode[T any] struct {
	value T
	next  *stackNode[T]
}

func (s *Stack[T]) Empty() bool { return s.top == nil }
func (s *Stack[T]) Push(v T)    { s.top = &stackNode[T]{value: v, next: s.top} }
func (s *Stack[T]) Pop() (T, error) {
	if s.top == nil {
		var zero T
		return zero, errors.New("Stack is empty")
	}
	n := s.top
	s.top = n.next
	return n.value, nil
}
func (s *Stack[T]) Top() (T, error) {
	if s.top == nil {
		var zero T
		return zero, errors.New("Stack is empty")
	}
	return s.top.value, nil
}

// SList is a singly linked list used for separate chaining in Set.
type SList struct{ head *slistNode }
type slistNode struct {
	value string
	next  *slistNode
}

func (l *SList) Contains(value string) bool {
	for p := l.head; p != nil; p = p.next {
		if p.value == value {
			return true
		}
	}
	return false
}
func (l *SList) Add(value string) bool {
	if l.Contains(value) {
		return false
	}
	l.head = &slistNode{value: value, next: l.head}
	return true
}
func (l *SList) Remove(value string) bool {
	link := &l.head
	for *link != nil {
		if (*link).value == value {
			*link = (*link).next
			return true
		}
		link = &(*link).next
	}
	return false
}
func (l *SList) Values(dst []string) []string {
	for p := l.head; p != nil; p = p.next {
		dst = append(dst, p.value)
	}
	return dst
}

// Set uses a hash table with linked-list collision chains.
type Set struct {
	name    string
	buckets []SList
	count   int
}

func NewSet(name string) *Set             { return &Set{name: name, buckets: make([]SList, 101)} }
func (s *Set) bucketFor(value string) int { return int(fnv1a(value) % uint64(len(s.buckets))) }
func (s *Set) Add(value string) bool {
	if !s.buckets[s.bucketFor(value)].Add(value) {
		return false
	}
	s.count++
	return true
}
func (s *Set) Remove(value string) bool {
	if !s.buckets[s.bucketFor(value)].Remove(value) {
		return false
	}
	s.count--
	return true
}
func (s *Set) Contains(value string) bool { return s.buckets[s.bucketFor(value)].Contains(value) }
func (s *Set) Values() []string {
	result := make([]string, 0, s.count)
	for i := range s.buckets {
		result = s.buckets[i].Values(result)
	}
	return result
}
func (s *Set) Print() string { return fmt.Sprintf("%s { %s }", s.name, strings.Join(s.Values(), ", ")) }

// DynamicArray keeps its own backing storage and capacity, rather than relying on
// an unbounded application-level collection.
type DynamicArray struct {
	name     string
	data     []string
	size     int
	capacity int
}

func NewDynamicArray(name string) *DynamicArray {
	return &DynamicArray{name: name, data: make([]string, 4), capacity: 4}
}
func (a *DynamicArray) Add(value string) {
	if a.size == a.capacity {
		newCapacity := a.capacity * 2
		if newCapacity == 0 {
			newCapacity = 4
		}
		newData := make([]string, newCapacity)
		copy(newData, a.data[:a.size])
		a.data, a.capacity = newData, newCapacity
	}
	a.data[a.size] = value
	a.size++
}
func (a *DynamicArray) RemoveAt(index int) error {
	if index < 0 || index >= a.size {
		return errors.New("Array index is out of range")
	}
	copy(a.data[index:a.size-1], a.data[index+1:a.size])
	a.size--
	return nil
}
func (a *DynamicArray) Values() []string { return append([]string(nil), a.data[:a.size]...) }
func (a *DynamicArray) Print() string {
	return fmt.Sprintf("%s = [%s]", a.name, strings.Join(a.Values(), ", "))
}
func (a *DynamicArray) AllSubsets() [][]string {
	var result [][]string
	current := make([]string, 0, a.size)
	seen := make(map[string]bool)
	makeKey := func(values []string) string {
		var b strings.Builder
		for _, v := range values {
			b.WriteString(strconv.Itoa(len(v)))
			b.WriteByte(':')
			b.WriteString(v)
		}
		return b.String()
	}
	for wanted := 0; wanted <= a.size; wanted++ {
		var generate func(start int)
		generate = func(start int) {
			if len(current) == wanted {
				key := makeKey(current)
				if !seen[key] {
					seen[key] = true
					result = append(result, append([]string{}, current...))
				}
				return
			}
			remaining := wanted - len(current)
			for i := start; i+remaining <= a.size; i++ {
				current = append(current, a.data[i])
				generate(i + 1)
				current = current[:len(current)-1]
			}
		}
		generate(0)
	}
	return result
}

// BinarySearchTree ignores duplicate keys and returns branch vertices in ascending order.
type BinarySearchTree struct{ root *treeNode }
type treeNode struct {
	value       int
	left, right *treeNode
}

func (t *BinarySearchTree) Insert(value int) {
	link := &t.root
	for *link != nil {
		if value < (*link).value {
			link = &(*link).left
		} else if value > (*link).value {
			link = &(*link).right
		} else {
			return
		}
	}
	*link = &treeNode{value: value}
}
func (t *BinarySearchTree) VerticesWithTwoChildren() []int {
	var result []int
	var walk func(*treeNode)
	walk = func(n *treeNode) {
		if n == nil {
			return
		}
		walk(n.left)
		if n.left != nil && n.right != nil {
			result = append(result, n.value)
		}
		walk(n.right)
	}
	walk(t.root)
	return result
}

// LRUCache combines a doubly linked list (recency order) and a hash map (lookup).
type LRUCache struct {
	capacity    int
	front, back *lruNode
	index       map[int64]*lruNode
}
type lruNode struct {
	key, value int64
	prev, next *lruNode
}

func NewLRUCache(capacity int) *LRUCache {
	return &LRUCache{capacity: capacity, index: make(map[int64]*lruNode)}
}
func (c *LRUCache) detach(n *lruNode) {
	if n.prev != nil {
		n.prev.next = n.next
	} else {
		c.front = n.next
	}
	if n.next != nil {
		n.next.prev = n.prev
	} else {
		c.back = n.prev
	}
	n.prev, n.next = nil, nil
}
func (c *LRUCache) pushFront(n *lruNode) {
	n.prev = nil
	n.next = c.front
	if c.front != nil {
		c.front.prev = n
	} else {
		c.back = n
	}
	c.front = n
}
func (c *LRUCache) appendBack(n *lruNode) {
	n.next = nil
	n.prev = c.back
	if c.back != nil {
		c.back.next = n
	} else {
		c.front = n
	}
	c.back = n
}
func (c *LRUCache) Set(key, value int64) {
	if n := c.index[key]; n != nil {
		n.value = value
		c.detach(n)
		c.pushFront(n)
		return
	}
	if len(c.index) == c.capacity {
		old := c.back
		c.detach(old)
		delete(c.index, old.key)
	}
	n := &lruNode{key: key, value: value}
	c.pushFront(n)
	c.index[key] = n
}
func (c *LRUCache) Get(key int64) int64 {
	n := c.index[key]
	if n == nil {
		return -1
	}
	c.detach(n)
	c.pushFront(n)
	return n.value
}
func (c *LRUCache) Entries() [][2]int64 {
	var result [][2]int64
	for n := c.front; n != nil; n = n.next {
		result = append(result, [2]int64{n.key, n.value})
	}
	return result
}
func (c *LRUCache) Print() string {
	entries := c.Entries()
	parts := make([]string, 0, len(entries))
	for _, e := range entries {
		parts = append(parts, fmt.Sprintf("%d -> %d", e[0], e[1]))
	}
	content := strings.Join(parts, ", ")
	if len(parts) == 0 {
		content = "empty"
	}
	return fmt.Sprintf("LRU (MRU -> LRU): %s\nCapacity: %d", content, c.capacity)
}

func parseNatural(text string) (int64, bool) {
	if text == "" {
		return 0, false
	}
	v, err := strconv.ParseInt(text, 10, 64)
	return v, err == nil && v > 0 && !strings.HasPrefix(text, "+")
}

func partitionSet(source *Set, targetText string) ([][]string, string) {
	target, ok := parseNatural(targetText)
	if !ok {
		return nil, "Target sum must be a positive natural number"
	}
	raw := source.Values()
	if len(raw) == 0 {
		return nil, "The source set is empty"
	}
	values := make([]int64, 0, len(raw))
	unique := make(map[int64]bool)
	var total int64
	for _, item := range raw {
		v, valid := parseNatural(item)
		if !valid {
			return nil, "The set must contain only positive integers"
		}
		if unique[v] {
			return nil, "The set contains duplicate numeric values"
		}
		unique[v] = true
		if total > math.MaxInt64-v {
			return nil, "The sum of set elements is too large"
		}
		total += v
		values = append(values, v)
	}
	if total%target != 0 {
		return nil, "The total sum is not divisible by the target sum"
	}
	partCount64 := total / target
	if partCount64 <= 0 || uint64(partCount64) > uint64(len(values)) {
		return nil, "The set cannot be divided into non-empty subsets with this sum"
	}
	for _, v := range values {
		if v > target {
			return nil, "An element is greater than the target subset sum"
		}
	}
	sort.Slice(values, func(i, j int) bool { return values[i] > values[j] })
	partCount := int(partCount64)
	sums := make([]int64, partCount)
	chosen := make([][]int64, partCount)
	var search func(int) bool
	search = func(index int) bool {
		if index == len(values) {
			return true
		}
		v := values[index]
		tried := make(map[int64]bool)
		for i := 0; i < partCount; i++ {
			if sums[i] > target-v || tried[sums[i]] {
				continue
			}
			tried[sums[i]] = true
			wasEmpty := sums[i] == 0
			sums[i] += v
			chosen[i] = append(chosen[i], v)
			if search(index + 1) {
				return true
			}
			chosen[i] = chosen[i][:len(chosen[i])-1]
			sums[i] -= v
			if wasEmpty {
				break
			}
		}
		return false
	}
	if !search(0) {
		return nil, "The set cannot be partitioned into subsets with the requested sum"
	}
	parts := make([][]string, partCount)
	for i := range chosen {
		partSet := NewSet(fmt.Sprintf("subset%d", i+1))
		for _, v := range chosen[i] {
			partSet.Add(strconv.FormatInt(v, 10))
		}
		parts[i] = partSet.Values()
	}
	return parts, ""
}

var _ = sort.Ints // Keep sort imported for the algorithm implementations above.
