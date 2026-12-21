package main

import (
	"fmt"
	"os"

	"github.com/sapie/sapie/server/internal/packaging"
)

func main() {
	if err := packaging.Run(os.Args[1:], os.Stdout); err != nil {
		fmt.Fprintln(os.Stderr, "SAPIE-package:", err)
		os.Exit(1)
	}
}
