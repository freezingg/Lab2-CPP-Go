package main

import (
	"fmt"
	"reflect"
	"testing"
)

func TestEvaluateExpression(t *testing.T) {
	cases := []struct {
		expression string
		want       int64
	}{
		{"(2 + 3) * 4", 20},
		{"-2 * (3 + 4)", -14},
		{"--5 + +3", 8},
		{"2--3*4", 14},
	}
	for _, tc := range cases {
		got, err := evaluateExpression(tc.expression)
		if err != nil || got != tc.want {
			t.Errorf("evaluateExpression(%q) = %d, %v; want %d", tc.expression, got, err, tc.want)
		}
	}
	if _, err := evaluateExpression("2 + * 3"); err == nil {
		t.Error("expected malformed expression to fail")
	}
}

func TestArraySubsets(t *testing.T) {
	a := NewDynamicArray("A")
	for _, value := range []string{"x", "y", "z"} {
		a.Add(value)
	}
	got := a.AllSubsets()
	want := [][]string{{}, {"x"}, {"y"}, {"z"}, {"x", "y"}, {"x", "z"}, {"y", "z"}, {"x", "y", "z"}}
	if !reflect.DeepEqual(got, want) {
		t.Fatalf("subsets = %#v; want %#v", got, want)
	}
}

func TestTreeBranches(t *testing.T) {
	var tree BinarySearchTree
	for _, value := range []int{7, 3, 2, 1, 9, 5, 4, 6, 8} {
		tree.Insert(value)
	}
	got := tree.VerticesWithTwoChildren()
	if !reflect.DeepEqual(got, []int{3, 5, 7}) {
		t.Fatalf("branches = %v", got)
	}
}

func TestLRUCacheRecency(t *testing.T) {
	cache := NewLRUCache(2)
	cache.Set(1, 2)
	cache.Set(2, 3)
	if got := cache.Get(1); got != 2 {
		t.Fatalf("GET 1 = %d", got)
	}
	cache.Set(3, 4)
	if got := cache.Get(2); got != -1 {
		t.Fatalf("evicted key 2 returned %d", got)
	}
	if got := cache.Get(1); got != 2 {
		t.Fatalf("GET 1 after eviction = %d", got)
	}
}

func TestRouteTableShortestPath(t *testing.T) {
	for _, method := range []HashMethod{HashLinear, HashDouble} {
		table := NewRouteHashTable(method)
		for _, route := range []Route{{"A", "B", 1}, {"B", "C", 2}, {"A", "C", 4}} {
			if added, err := table.Add(route.From, route.To, route.Delay); err != nil || !added {
				t.Fatalf("add route failed: %v", err)
			}
		}
		result := table.ShortestPath("A", "C")
		if !result.Reachable || result.Delay != 3 || !reflect.DeepEqual(result.Path, []string{"A", "B", "C"}) {
			t.Fatalf("unexpected path for %s: %+v", method, result)
		}
	}
}

func TestPartitionSet(t *testing.T) {
	s := NewSet("S")
	for _, value := range []string{"4", "10", "5", "1", "3", "7"} {
		s.Add(value)
	}
	parts, message := partitionSet(s, "10")
	if message != "" {
		t.Fatalf("partition failed: %s", message)
	}
	if len(parts) != 3 {
		t.Fatalf("got %d subsets, want 3", len(parts))
	}
	for _, part := range parts {
		var sum int
		for _, value := range part {
			var n int
			_, _ = fmt.Sscan(value, &n)
			sum += n
		}
		if sum != 10 {
			t.Fatalf("subset %v has sum %d, want 10", part, sum)
		}
	}
}
