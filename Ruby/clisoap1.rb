require 'sinatra'

set :port, 8000


get '/clisoap1.rb' do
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

  envelope_escaped = envelope.gsub('"', '\\"')
  comando = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d \"#{envelope_escaped}\""

  begin
    xml_response = `#{comando}`
    if xml_response.include?("<m:NumberToWordsResult>")
      resultado_en = xml_response.match(/<m:NumberToWordsResult>(.*?)<\/m:NumberToWordsResult>/)[1].strip
    else
      resultado_en = "Error: Respuesta del servicio SOAP con formato inválido."
    end
  rescue => e
    resultado_en = "Fallo de conexión en red: #{e.message}"
  end

  content_type 'text/plain; charset=utf-8'
  resultado_en
end