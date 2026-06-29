package main

import (
	"fmt"
	"net/http"
	"strconv"
)


func numeroALetras(n int) string {
	if n == 0 {
		return "cero"
	}

	unidades := []string{"", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez",
		"once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve"}
	decenas := []string{"", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"}
	centenas := []string{"", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos"}

	if n < 20 {
		return unidades[n]
	}
	if n < 30 {
		if n == 20 {
			return "veinte"
		}
		return "veinti" + unidades[n%20]
	}
	if n < 100 {
		residuo := n % 10
		if residuo != 0 {
			return decenas[n/10] + " y " + unidades[residuo]
		}
		return decenas[n/10]
	}
	if n == 100 {
		return "cien"
	}
	if n < 1000 {
		residuo := n % 100
		if residuo != 0 {
			return centenas[n/100] + " " + numeroALetras(residuo)
		}
		return centenas[n/100]
	}
	if n == 1000 {
		return "mil"
	}
	if n < 1000000 {
		miles := n / 1000
		residuo := n % 1000
		prefijoMil := ""
		if miles != 1 {
			prefijoMil = numeroALetras(miles) + " "
		}
		if residuo != 0 {
			return prefijoMil + "mil " + numeroALetras(residuo)
		}
		return prefijoMil + "mil"
	}

	return "Número fuera de rango"
}

func main() {
	http.HandleFunc("/conintl.go", func(w http.ResponseWriter, r *http.Request) {
		numeroStr := r.URL.Query().Get("n")
		if numeroStr == "" {
			numeroStr = "10"
		}


		numeroInt, err := strconv.Atoi(numeroStr)
		if err != nil {
			numeroInt = 10
		}

		resultado := numeroALetras(numeroInt)

		w.Header().Set("Content-Type", "text/plain; charset=utf-8")
		fmt.Fprint(w, resultado)
	})

	fmt.Println("Go Punto 3 activo en http://localhost:8002/conintl.go?n=10")
	http.ListenAndServe(":8002", nil)
}