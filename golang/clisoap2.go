package main

import (
	"bytes"
	"encoding/json"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"strings"
)


type ApertiumResponse struct {
	ResponseData struct {
		TranslatedText string `json:"translatedText"`
	} `json:"responseData"`
}

func main() {
	http.HandleFunc("/clisoap2.go", func(w http.ResponseWriter, r *http.Request) {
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

		respSoap, err := http.Post("https://www.dataaccess.com/webservicesserver/NumberConversion.wso", "text/xml; charset=utf-8", bytes.NewBufferString(envelope))
		if err != nil {
			w.Header().Set("Content-Type", "text/plain; charset=utf-8")
			fmt.Fprintf(w, "Error SOAP: %v", err)
			return
		}
		defer respSoap.Body.Close()

		bodySoap, _ := io.ReadAll(respSoap.Body)
		xmlResponse := string(bodySoap)

		resultadoFinal := "Error al procesar."

		if strings.Contains(xmlResponse, "<m:NumberToWordsResult>") {
			inicio := strings.Index(xmlResponse, "<m:NumberToWordsResult>") + 23
			fin := strings.Index(xmlResponse, "</m:NumberToWordsResult>")
			if fin > inicio {
				textoIngles := strings.TrimSpace(xmlResponse[inicio:fin])

				
				urlTrad := fmt.Sprintf("https://www.apertium.org/apy/translate?langpair=eng|spa&q=%s", url.QueryEscape(textoIngles))
				
				respTrad, err := http.Get(urlTrad)
				if err == nil {
					defer respTrad.Body.Close()
					bodyTrad, _ := io.ReadAll(respTrad.Body)

					
					var apiRes ApertiumResponse
					if json.Unmarshal(bodyTrad, &apiRes) == nil {
						resultadoFinal = strings.ToLower(strings.TrimSpace(apiRes.ResponseData.TranslatedText))
					} else {
						resultadoFinal = "Error: Estructura JSON de traducción desconocida o inválida."
					}
				} else {
					resultadoFinal = "Error de conexión con el servicio de traducción."
				}
			}
		} else {
			resultadoFinal = "Error: El servidor SOAP no devolvió el nodo esperado."
		}

		w.Header().Set("Content-Type", "text/plain; charset=utf-8")
		fmt.Fprint(w, resultadoFinal)
	})

	fmt.Println("Go Punto 2 activo en http://localhost:8001/clisoap2.go?n=10")
	http.ListenAndServe(":8001", nil)
}