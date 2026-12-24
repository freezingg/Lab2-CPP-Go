package main

import (
	"container/heap"
	"errors"
	"fmt"
	"hash/fnv"
	"math"
	"strings"
)

type HashMethod int

const (
	HashLinear HashMethod = iota
	HashDouble
)

func parseHashMethod(text string) (HashMethod, error) {
	switch strings.ToUpper(text) {
	case "LINEAR", "L":
		return HashLinear, nil
	case "DOUBLE", "DOUBLE_HASHING", "D":
		return HashDouble, nil
	default:
		return 0, errors.New("Hash method must be LINEAR or DOUBLE")
	}
}
func (m HashMethod) String() string {
	if m == HashLinear {
		return "LINEAR"
	}
	return "DOUBLE"
}

func fnv1a(text string) uint64 {
	h := fnv.New64a()
	_, _ = h.Write([]byte(text))
	return h.Sum64()
}
func fnvSecondary(text string) uint64 {
	// A different seed provides an independent probing step.
	const offset uint64 = 7809847782465536322
	const prime uint64 = 1099511628211
	h := offset
	for i := 0; i < len(text); i++ {
		h ^= uint64(text[i])
		h *= prime
	}
	return h
}

type Route struct {
	From, To string
	Delay    int64
}
type routeSlotState uint8

const (
	slotEmpty routeSlotState = iota
	slotOccupied
	slotDeleted
)

type routeSlot struct {
	state routeSlotState
	route Route
	key   string
}
type RouteHashTable struct {
	method                     HashMethod
	slots                      []routeSlot
	size                       int
	probeCount, operationCount uint64
}

func isPrime(n int) bool {
	if n < 2 {
		return false
	}
	for d := 2; d <= n/d; d++ {
		if n%d == 0 {
			return false
		}
	}
	return true
}
func nextPrime(n int) int {
	for !isPrime(n) {
		n++
	}
	return n
}
func NewRouteHashTable(method HashMethod) *RouteHashTable {
	return &RouteHashTable{method: method, slots: make([]routeSlot, nextPrime(101))}
}
func makeRouteKey(from, to string) string { return fmt.Sprintf("%d:%s%s", len(from), from, to) }
func (t *RouteHashTable) probeIndex(key string, attempt int) int {
	cap := len(t.slots)
	first := int(fnv1a(key) % uint64(cap))
	if t.method == HashLinear {
		return (first + attempt) % cap
	}
	step := 1 + int(fnvSecondary(key)%uint64(cap-1))
	return (first + (attempt*step)%cap) % cap
}
func (t *RouteHashTable) findIndex(key string) int {
	for attempt := 0; attempt < len(t.slots); attempt++ {
		idx := t.probeIndex(key, attempt)
		t.probeCount++
		s := t.slots[idx]
		if s.state == slotEmpty {
			return -1
		}
		if s.state == slotOccupied && s.key == key {
			return idx
		}
	}
	return -1
}
func (t *RouteHashTable) insertionIndex(key string) (int, bool, error) {
	firstDeleted := -1
	for attempt := 0; attempt < len(t.slots); attempt++ {
		idx := t.probeIndex(key, attempt)
		t.probeCount++
		s := t.slots[idx]
		if s.state == slotOccupied && s.key == key {
			return idx, true, nil
		}
		if s.state == slotDeleted && firstDeleted < 0 {
			firstDeleted = idx
		}
		if s.state == slotEmpty {
			if firstDeleted >= 0 {
				return firstDeleted, false, nil
			}
			return idx, false, nil
		}
	}
	if firstDeleted >= 0 {
		return firstDeleted, false, nil
	}
	return -1, false, errors.New("Hash table is full")
}
func (t *RouteHashTable) rehash(capacity int) {
	old := t.slots
	t.slots = make([]routeSlot, nextPrime(capacity))
	t.size = 0
	for _, s := range old {
		if s.state == slotOccupied {
			_, _ = t.Add(s.route.From, s.route.To, s.route.Delay)
		}
	}
}
func (t *RouteHashTable) Add(from, to string, delay int64) (bool, error) {
	if delay < 0 {
		return false, errors.New("Route delay cannot be negative")
	}
	if (t.size+1)*10 >= len(t.slots)*7 {
		t.rehash(len(t.slots)*2 + 1)
	}
	key := makeRouteKey(from, to)
	idx, exists, err := t.insertionIndex(key)
	if err != nil {
		return false, err
	}
	t.operationCount++
	if exists {
		return false, nil
	}
	t.slots[idx] = routeSlot{state: slotOccupied, key: key, route: Route{From: from, To: to, Delay: delay}}
	t.size++
	return true, nil
}
func (t *RouteHashTable) Update(from, to string, delay int64) bool {
	if delay < 0 {
		return false
	}
	idx := t.findIndex(makeRouteKey(from, to))
	t.operationCount++
	if idx < 0 {
		return false
	}
	t.slots[idx].route.Delay = delay
	return true
}
func (t *RouteHashTable) AddOrUpdate(from, to string, delay int64) error {
	if !t.Update(from, to, delay) {
		_, err := t.Add(from, to, delay)
		return err
	}
	return nil
}
func (t *RouteHashTable) Remove(from, to string) bool {
	idx := t.findIndex(makeRouteKey(from, to))
	t.operationCount++
	if idx < 0 {
		return false
	}
	t.slots[idx].state = slotDeleted
	t.slots[idx].key = ""
	t.size--
	return true
}
func (t *RouteHashTable) Find(from, to string) (int64, bool) {
	idx := t.findIndex(makeRouteKey(from, to))
	t.operationCount++
	if idx < 0 {
		return 0, false
	}
	return t.slots[idx].route.Delay, true
}
func (t *RouteHashTable) Routes() []Route {
	result := make([]Route, 0, t.size)
	for _, s := range t.slots {
		if s.state == slotOccupied {
			result = append(result, s.route)
		}
	}
	return result
}
func (t *RouteHashTable) AverageProbes() float64 {
	if t.operationCount == 0 {
		return 0
	}
	return float64(t.probeCount) / float64(t.operationCount)
}

type pathItem struct {
	vertex   string
	distance int64
	index    int
}
type pathHeap []*pathItem

func (h pathHeap) Len() int           { return len(h) }
func (h pathHeap) Less(i, j int) bool { return h[i].distance < h[j].distance }
func (h pathHeap) Swap(i, j int)      { h[i], h[j] = h[j], h[i]; h[i].index = i; h[j].index = j }
func (h *pathHeap) Push(x any)        { item := x.(*pathItem); item.index = len(*h); *h = append(*h, item) }
func (h *pathHeap) Pop() any {
	old := *h
	n := len(old)
	item := old[n-1]
	old[n-1] = nil
	*h = old[:n-1]
	return item
}

type PathResult struct {
	Reachable bool
	Delay     int64
	Path      []string
}

func (t *RouteHashTable) ShortestPath(start, finish string) PathResult {
	if start == "" || finish == "" {
		return PathResult{}
	}
	if start == finish {
		return PathResult{Reachable: true, Path: []string{start}}
	}
	graph := make(map[string][]Route)
	for _, r := range t.Routes() {
		graph[r.From] = append(graph[r.From], r)
	}
	dist := map[string]int64{start: 0}
	previous := make(map[string]string)
	q := pathHeap{&pathItem{vertex: start, distance: 0}}
	heap.Init(&q)
	for q.Len() > 0 {
		item := heap.Pop(&q).(*pathItem)
		if d, ok := dist[item.vertex]; !ok || d != item.distance {
			continue
		}
		if item.vertex == finish {
			break
		}
		for _, edge := range graph[item.vertex] {
			if item.distance > math.MaxInt64-edge.Delay {
				continue
			}
			candidate := item.distance + edge.Delay
			old, ok := dist[edge.To]
			if !ok || candidate < old {
				dist[edge.To] = candidate
				previous[edge.To] = item.vertex
				heap.Push(&q, &pathItem{vertex: edge.To, distance: candidate})
			}
		}
	}
	final, ok := dist[finish]
	if !ok {
		return PathResult{}
	}
	var reverse []string
	for vertex := finish; ; vertex = previous[vertex] {
		reverse = append(reverse, vertex)
		if vertex == start {
			break
		}
	}
	path := make([]string, len(reverse))
	for i := range reverse {
		path[len(reverse)-1-i] = reverse[i]
	}
	return PathResult{Reachable: true, Delay: final, Path: path}
}
