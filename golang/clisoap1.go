package main

import (
	"bytes"
	"fmt"
	"io"
	"net/http"
	"strings"
)

func main() {
	
	http.HandleFunc("/clisoap1.go", func(w http.ResponseWriter, r *http.Request) {
		
		numero := r.URL.Query().Get("n")
		if numero == "" {
			numero = "10"
		}

		
		envelope := fmt.Sprintf(`<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>%s</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>`, numero)

	
		endpoint := "https://www.dataaccess.com/webservicesserver/NumberConversion.wso"
		resp, err := http.Post(endpoint, "text/xml; charset=utf-8", bytes.NewBufferString(envelope))
		if err != nil {
			w.Header().Set("Content-Type", "text/plain; charset=utf-8")
			fmt.Fprintf(w, "Error de red: %v", err)
			return
		}
		defer resp.Body.Close()

		body, _ := io.ReadAll(resp.Body)
		xmlResponse := string(body)

		
		resultadoEn := "Error: Respuesta inválida."
		if strings.Contains(xmlResponse, "<m:NumberToWordsResult>") {
			inicio := strings.Index(xmlResponse, "<m:NumberToWordsResult>") + 23
			fin := strings.Index(xmlResponse, "</m:NumberToWordsResult>")
			if fin > inicio {
				resultadoEn = strings.TrimSpace(xmlResponse[inicio:fin])
			}
		}

		
		w.Header().Set("Content-Type", "text/plain; charset=utf-8")
		fmt.Fprint(w, resultadoEn)
	})

	fmt.Println("Go Punto 1 activo en http://localhost:8000/clisoap1.go?n=10")
	http.ListenAndServe(":8000", nil)
}