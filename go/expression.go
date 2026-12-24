package main

import (
	"errors"
	"fmt"
	"math"
	"unicode"
)

const expressionLimit int64 = 2_000_000_000

func precedence(op rune) int {
	switch op {
	case '~':
		return 3
	case '*':
		return 2
	case '+', '-':
		return 1
	default:
		return 0
	}
}

func applyBinary(a, b int64, op rune) (int64, error) {
	var value int64
	switch op {
	case '+':
		value = a + b
	case '-':
		value = a - b
	case '*':
		value = a * b // operands are already bounded by 2e9, so int64 is sufficient.
	default:
		return 0, errors.New("Unknown operator")
	}
	if value < -expressionLimit || value > expressionLimit {
		return 0, errors.New("Intermediate value is out of range")
	}
	return value, nil
}

func reduceExpression(values *Stack[int64], ops *Stack[rune]) error {
	op, err := ops.Pop()
	if err != nil {
		return err
	}
	if op == '~' {
		v, err := values.Pop()
		if err != nil {
			return errors.New("Invalid expression")
		}
		values.Push(-v)
		return nil
	}
	right, err := values.Pop()
	if err != nil {
		return errors.New("Invalid expression")
	}
	left, err := values.Pop()
	if err != nil {
		return errors.New("Invalid expression")
	}
	value, err := applyBinary(left, right, op)
	if err != nil {
		return err
	}
	values.Push(value)
	return nil
}

func evaluateExpression(s string) (int64, error) {
	var values Stack[int64]
	var ops Stack[rune]
	expectValue, sawToken := true, false
	runes := []rune(s)
	for i := 0; i < len(runes); {
		c := runes[i]
		if unicode.IsSpace(c) {
			i++
			continue
		}
		sawToken = true
		if c >= '0' && c <= '9' {
			if !expectValue {
				return 0, errors.New("Missing operator")
			}
			var number int64
			for i < len(runes) && runes[i] >= '0' && runes[i] <= '9' {
				digit := int64(runes[i] - '0')
				if number > (expressionLimit-digit)/10 {
					return 0, errors.New("Operand is out of range")
				}
				number = number*10 + digit
				i++
			}
			values.Push(number)
			expectValue = false
			for !ops.Empty() {
				top, _ := ops.Top()
				if top != '~' {
					break
				}
				if err := reduceExpression(&values, &ops); err != nil {
					return 0, err
				}
			}
			continue
		}
		i++
		switch c {
		case '(':
			if !expectValue {
				return 0, errors.New("Missing operator before parenthesis")
			}
			ops.Push(c)
		case ')':
			if expectValue {
				return 0, errors.New("Empty or incomplete parentheses")
			}
			for !ops.Empty() {
				top, _ := ops.Top()
				if top == '(' {
					break
				}
				if err := reduceExpression(&values, &ops); err != nil {
					return 0, err
				}
			}
			if ops.Empty() {
				return 0, errors.New("Unmatched closing parenthesis")
			}
			_, _ = ops.Pop()
			for !ops.Empty() {
				top, _ := ops.Top()
				if top != '~' {
					break
				}
				if err := reduceExpression(&values, &ops); err != nil {
					return 0, err
				}
			}
			expectValue = false
		case '+', '-', '*':
			if expectValue {
				if c == '+' {
					continue
				}
				if c == '-' {
					ops.Push('~')
					continue
				}
				return 0, errors.New("Operator without left operand")
			}
			for !ops.Empty() {
				top, _ := ops.Top()
				if top == '(' || precedence(top) < precedence(c) {
					break
				}
				if err := reduceExpression(&values, &ops); err != nil {
					return 0, err
				}
			}
			ops.Push(c)
			expectValue = true
		default:
			return 0, errors.New("Invalid character in expression")
		}
	}
	if !sawToken || expectValue {
		return 0, errors.New("Incomplete expression")
	}
	for !ops.Empty() {
		top, _ := ops.Top()
		if top == '(' {
			return 0, errors.New("Unmatched opening parenthesis")
		}
		if err := reduceExpression(&values, &ops); err != nil {
			return 0, err
		}
	}
	result, err := values.Pop()
	if err != nil {
		return 0, err
	}
	if !values.Empty() {
		return 0, fmt.Errorf("Invalid expression")
	}
	if result == math.MinInt64 {
		return 0, errors.New("Intermediate value is out of range")
	}
	return result, nil
}
