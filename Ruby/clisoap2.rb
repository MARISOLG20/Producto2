require 'sinatra'
require 'json'

set :port, 8001


get '/clisoap2.rb' do
  numero = params['n'] || "10"

  
  envelope = <<~XML
    <?xml version="1.0" encoding="utf-8"?>
    <soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
      <soap:Body>
        <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
          <ubiNum>#{numero}</ubiNum>
        </NumberToWords>
      </soap:Body>
    </soap:Envelope>
  XML

  begin
    envelope_escaped = envelope.gsub('"', '\\"')
    comando_soap = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d \"#{envelope_escaped}\""
    xml_response = `#{comando_soap}`

    if xml_response.include?("<m:NumberToWordsResult>")
    
      texto_ingles = xml_response.match(/<m:NumberToWordsResult>(.*?)<\/m:NumberToWordsResult>/)[1].strip
      
     
      texto_url = texto_ingles.gsub(" ", "%20")
      
     
      comando_trad = "curl -s \"https://www.apertium.org/apy/translate?langpair=eng|spa&q=#{texto_url}\""
      
      json_response = `#{comando_trad}`
      datos_traduccion = JSON.parse(json_response)
      

      texto_traducido = datos_traduccion["responseData"]["translatedText"]

      
      resultado_es = texto_traducido.force_encoding('UTF-8').strip.downcase
    else
      resultado_es = "Error: El servidor SOAP no respondió con un XML válido."
    end
  rescue => e
    resultado_es = "Error en el flujo distribuido: #{e.message}"
  end


  content_type 'text/plain; charset=utf-8'
  resultado_es
end