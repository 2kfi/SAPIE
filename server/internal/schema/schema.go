// Package schema validates SAPIE distribution documents against the versioned
// JSON Schemas shipped with the server and package authoring CLI.
package schema

import (
	"bytes"
	"embed"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"math"
	"regexp"
	"strings"
	"time"
)

//go:embed schemas/*.json
var documents embed.FS

var schemaFiles = map[string]string{
	"library-v1":         "schemas/library-v1.schema.json",
	"metadata-v1":        "schemas/metadata-v1.schema.json",
	"artifact-files-v1":  "schemas/artifact-files-v1.schema.json",
	"package-receipt-v1": "schemas/package-receipt-v1.schema.json",
}

// Validate checks a JSON document against one of the embedded, versioned schemas.
func Validate(name string, data []byte) error {
	filename, ok := schemaFiles[name]
	if !ok {
		return fmt.Errorf("unknown SAPIE schema %q", name)
	}
	raw, err := documents.ReadFile(filename)
	if err != nil {
		return fmt.Errorf("read schema %s: %w", name, err)
	}
	var definition map[string]any
	if err := json.Unmarshal(raw, &definition); err != nil {
		return fmt.Errorf("decode embedded schema %s: %w", name, err)
	}
	definition, err = expandRefs(definition, definition)
	if err != nil {
		return fmt.Errorf("resolve schema references: %w", err)
	}
	decoder := json.NewDecoder(bytes.NewReader(data))
	decoder.UseNumber()
	var value any
	if err := decoder.Decode(&value); err != nil {
		return fmt.Errorf("decode JSON: %w", err)
	}
	var trailing any
	if err := decoder.Decode(&trailing); !errors.Is(err, io.EOF) {
		if err == nil {
			return fmt.Errorf("document contains more than one JSON value")
		}
		return fmt.Errorf("decode trailing JSON: %w", err)
	}
	if err := validateValue(value, definition, "$"); err != nil {
		return err
	}
	return validateSemantics(name, value)
}

func validateValue(value any, definition map[string]any, location string) error {
	if expected, ok := definition["type"].(string); ok && !matchesType(value, expected) {
		return fmt.Errorf("%s: expected %s", location, expected)
	}
	if choices, ok := definition["enum"].([]any); ok {
		found := false
		for _, choice := range choices {
			if equalJSON(choice, value) {
				found = true
				break
			}
		}
		if !found {
			return fmt.Errorf("%s: value is not one of %v", location, choices)
		}
	}
	switch typed := value.(type) {
	case map[string]any:
		required, _ := definition["required"].([]any)
		for _, item := range required {
			key, ok := item.(string)
			if !ok {
				return fmt.Errorf("%s: invalid required declaration in schema", location)
			}
			if _, exists := typed[key]; !exists {
				return fmt.Errorf("%s.%s: required property is missing", location, key)
			}
		}
		properties, _ := definition["properties"].(map[string]any)
		additional, hasAdditional := definition["additionalProperties"]
		for key, child := range typed {
			property, exists := properties[key]
			if !exists {
				if hasAdditional && additional == false {
					return fmt.Errorf("%s.%s: additional property is not allowed", location, key)
				}
				if schema, ok := additional.(map[string]any); ok {
					if err := validateValue(child, schema, location+"."+key); err != nil {
						return err
					}
				}
				continue
			}
			schema, ok := property.(map[string]any)
			if !ok {
				return fmt.Errorf("%s.%s: invalid property schema", location, key)
			}
			if err := validateValue(child, schema, location+"."+key); err != nil {
				return err
			}
		}
	case []any:
		if minimum, ok := integer(definition["minItems"]); ok && len(typed) < minimum {
			return fmt.Errorf("%s: requires at least %d items", location, minimum)
		}
		if maximum, ok := integer(definition["maxItems"]); ok && len(typed) > maximum {
			return fmt.Errorf("%s: allows at most %d items", location, maximum)
		}
		if itemSchema, ok := definition["items"].(map[string]any); ok {
			for index, child := range typed {
				if err := validateValue(child, itemSchema, fmt.Sprintf("%s[%d]", location, index)); err != nil {
					return err
				}
			}
		}
	case string:
		if minimum, ok := integer(definition["minLength"]); ok && len([]rune(typed)) < minimum {
			return fmt.Errorf("%s: string is shorter than %d characters", location, minimum)
		}
		if maximum, ok := integer(definition["maxLength"]); ok && len([]rune(typed)) > maximum {
			return fmt.Errorf("%s: string is longer than %d characters", location, maximum)
		}
		if expression, ok := definition["pattern"].(string); ok {
			matched, err := regexp.MatchString(expression, typed)
			if err != nil || !matched {
				return fmt.Errorf("%s: string does not match required pattern %q", location, expression)
			}
		}
		if format, ok := definition["format"].(string); ok {
			switch format {
			case "date":
				if _, err := time.Parse("2006-01-02", typed); err != nil {
					return fmt.Errorf("%s: expected an ISO date", location)
				}
			case "date-time":
				if _, err := time.Parse(time.RFC3339, typed); err != nil {
					return fmt.Errorf("%s: expected an RFC3339 date-time", location)
				}
			}
		}
	}
	if number, ok := numeric(value); ok {
		if minimum, exists := numeric(definition["minimum"]); exists && number < minimum {
			return fmt.Errorf("%s: number must be at least %v", location, minimum)
		}
		if maximum, exists := numeric(definition["maximum"]); exists && number > maximum {
			return fmt.Errorf("%s: number must be at most %v", location, maximum)
		}
	}
	return nil
}

func matchesType(value any, expected string) bool {
	switch expected {
	case "object":
		_, ok := value.(map[string]any)
		return ok
	case "array":
		_, ok := value.([]any)
		return ok
	case "string":
		_, ok := value.(string)
		return ok
	case "boolean":
		_, ok := value.(bool)
		return ok
	case "integer":
		number, ok := numeric(value)
		return ok && math.Trunc(number) == number
	case "number":
		_, ok := numeric(value)
		return ok
	case "null":
		return value == nil
	default:
		return false
	}
}

func numeric(value any) (float64, bool) {
	switch number := value.(type) {
	case json.Number:
		value, err := number.Float64()
		return value, err == nil
	case float64:
		return number, true
	case int:
		return float64(number), true
	case int64:
		return float64(number), true
	default:
		return 0, false
	}
}

func integer(value any) (int, bool) {
	number, ok := numeric(value)
	return int(number), ok && math.Trunc(number) == number
}

// CheckConditionShape rejects expression operators the first schema version does not support.
// Semantic reference/cycle validation is performed by the package validator.
func CheckConditionShape(value any, location string) error {
	object, ok := value.(map[string]any)
	if !ok {
		return fmt.Errorf("%s: dependency expression must be an object", location)
	}
	if len(object) != 1 {
		return fmt.Errorf("%s: dependency expressions must contain exactly one operator", location)
	}
	for operator, raw := range object {
		if operator != "all" && operator != "any" {
			return fmt.Errorf("%s: unsupported dependency operator %q", location, operator)
		}
		children, ok := raw.([]any)
		if !ok {
			return fmt.Errorf("%s.%s: expected an array", location, operator)
		}
		for index, child := range children {
			if condition, ok := child.(map[string]any); ok {
				if _, isNested := condition["all"]; isNested {
					if err := CheckConditionShape(condition, fmt.Sprintf("%s.%s[%d]", location, operator, index)); err != nil {
						return err
					}
				} else if _, isNested := condition["any"]; isNested {
					if err := CheckConditionShape(condition, fmt.Sprintf("%s.%s[%d]", location, operator, index)); err != nil {
						return err
					}
				} else {
					if err := checkPredicate(condition, fmt.Sprintf("%s.%s[%d]", location, operator, index)); err != nil {
						return err
					}
				}
			} else {
				return fmt.Errorf("%s.%s[%d]: expected a condition object", location, operator, index)
			}
		}
	}
	return nil
}

func checkPredicate(value map[string]any, location string) error {
	kind, _ := value["type"].(string)
	status, _ := value["status"].(string)
	switch kind {
	case "artifact":
		artifactID, _ := value["artifact_id"].(string)
		if strings.TrimSpace(artifactID) == "" || status != "installed" {
			return fmt.Errorf("%s: artifact condition requires artifact_id and installed status", location)
		}
	case "game":
		gameID, _ := value["game_id"].(string)
		if strings.TrimSpace(gameID) == "" || status != "installed" {
			return fmt.Errorf("%s: game condition requires game_id and installed status", location)
		}
	default:
		return fmt.Errorf("%s: dependency type must be artifact or game", location)
	}
	for key := range value {
		if key != "type" && key != "artifact_id" && key != "game_id" && key != "status" {
			return fmt.Errorf("%s: unsupported condition field %q", location, key)
		}
	}
	return nil
}

func equalJSON(left, right any) bool {
	if a, ok := numeric(left); ok {
		if b, ok := numeric(right); ok {
			return a == b
		}
	}
	return fmt.Sprintf("%T:%v", left, left) == fmt.Sprintf("%T:%v", right, right)
}

func expandRefs(node any, root map[string]any) (map[string]any, error) {
	expanded, err := expandNode(node, root)
	if err != nil {
		return nil, err
	}
	result, ok := expanded.(map[string]any)
	if !ok {
		return nil, fmt.Errorf("schema root must be an object")
	}
	return result, nil
}

func expandNode(node any, root map[string]any) (any, error) {
	switch value := node.(type) {
	case map[string]any:
		if reference, ok := value["$ref"].(string); ok {
			target, err := resolvePointer(root, reference)
			if err != nil {
				return nil, err
			}
			expandedTarget, err := expandNode(target, root)
			if err != nil {
				return nil, err
			}
			merged, ok := expandedTarget.(map[string]any)
			if !ok {
				return nil, fmt.Errorf("reference %q does not resolve to an object", reference)
			}
			for key, child := range value {
				if key == "$ref" {
					continue
				}
				expandedChild, err := expandNode(child, root)
				if err != nil {
					return nil, err
				}
				merged[key] = expandedChild
			}
			return merged, nil
		}
		for key, child := range value {
			expandedChild, err := expandNode(child, root)
			if err != nil {
				return nil, err
			}
			value[key] = expandedChild
		}
		return value, nil
	case []any:
		for index, child := range value {
			expandedChild, err := expandNode(child, root)
			if err != nil {
				return nil, err
			}
			value[index] = expandedChild
		}
		return value, nil
	default:
		return node, nil
	}
}

func resolvePointer(root map[string]any, reference string) (any, error) {
	if !strings.HasPrefix(reference, "#/") {
		return nil, fmt.Errorf("only local JSON Schema references are supported: %q", reference)
	}
	var current any = root
	for _, rawPart := range strings.Split(strings.TrimPrefix(reference, "#/"), "/") {
		part := strings.ReplaceAll(strings.ReplaceAll(rawPart, "~1", "/"), "~0", "~")
		object, ok := current.(map[string]any)
		if !ok {
			return nil, fmt.Errorf("invalid JSON Schema reference %q", reference)
		}
		var exists bool
		current, exists = object[part]
		if !exists {
			return nil, fmt.Errorf("unresolved JSON Schema reference %q", reference)
		}
	}
	return current, nil
}

func validateSemantics(name string, value any) error {
	switch name {
	case "metadata-v1":
		document, ok := value.(map[string]any)
		if !ok {
			return fmt.Errorf("$: metadata document must be an object")
		}
		game, _ := document["game"].(map[string]any)
		isSteam, _ := game["is_steam_game"].(bool)
		steam, hasSteam := game["steam"].(map[string]any)
		if isSteam {
			if !hasSteam {
				return fmt.Errorf("$.game.steam: Steam games require a Steam App ID")
			}
			appID, ok := numeric(steam["appid"])
			if !ok || appID < 1 {
				return fmt.Errorf("$.game.steam.appid: Steam App ID must be positive")
			}
		} else if hasSteam {
			return fmt.Errorf("$.game.steam: non-Steam games must omit this object")
		}
		installation, _ := document["installation"].(map[string]any)
		artifacts, _ := installation["artifacts"].([]any)
		for index, raw := range artifacts {
			artifact, _ := raw.(map[string]any)
			install, _ := artifact["install"].(map[string]any)
			dependency, ok := install["depends_on"]
			if !ok {
				return fmt.Errorf("$.installation.artifacts[%d].install.depends_on is required", index)
			}
			if err := CheckConditionShape(dependency, fmt.Sprintf("$.installation.artifacts[%d].install.depends_on", index)); err != nil {
				return err
			}
		}
	case "library-v1":
		document, _ := value.(map[string]any)
		games, _ := document["games"].([]any)
		seen := map[string]bool{}
		for index, raw := range games {
			game, _ := raw.(map[string]any)
			id, _ := game["id"].(string)
			if seen[id] {
				return fmt.Errorf("$.games[%d].id: duplicate game ID %s", index, id)
			}
			seen[id] = true
			metadata, _ := game["metadata"].(string)
			if metadata != id+"/metadata.json" {
				return fmt.Errorf("$.games[%d].metadata: path must be %s/metadata.json", index, id)
			}
			if poster, ok := game["poster"].(string); ok && !strings.HasPrefix(poster, id+"/metadata_art/") {
				return fmt.Errorf("$.games[%d].poster: path must stay under this game's metadata_art directory", index)
			}
		}
	}
	return nil
}
