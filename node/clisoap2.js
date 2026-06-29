const http = require('http');
const https = require('https');
const url = require('url');

const server = http.createServer((req, res) => {
    const parsedUrl = url.parse(req.url, true);
    const pathname = parsedUrl.pathname;

    if (pathname !== '/clisoap2.js') {
        res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end('Error 404: Ruta no encontrada');
        return;
    }

    const numero = parsedUrl.query.n || '10';

    const envelope = `<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>${numero}</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>`;

    const soapOptions = {
        hostname: 'www.dataaccess.com',
        path: '/webservicesserver/NumberConversion.wso',
        method: 'POST',
        family: 4, 
        headers: {
            'Content-Type': 'text/xml; charset=utf-8',
            'Content-Length': Buffer.byteLength(envelope),
            'User-Agent': 'NodeJS-SOAP-Client'
        }
    };

    const reqSoap = https.request(soapOptions, (resSoap) => {
        let xmlResponse = '';
        resSoap.on('data', (chunk) => { xmlResponse += chunk; });
        resSoap.on('end', () => {
            if (xmlResponse.includes('<m:NumberToWordsResult>')) {
                const inicio = xmlResponse.indexOf('<m:NumberToWordsResult>') + 23;
                const fin = xmlResponse.indexOf('</m:NumberToWordsResult>');
                const textoIngles = xmlResponse.substring(inicio, fin).trim();

                
                const urlTrad = `/apy/translate?langpair=eng|spa&q=${encodeURIComponent(textoIngles)}`;
                
                const tradOptions = {
                    hostname: 'www.apertium.org',
                    path: urlTrad,
                    method: 'GET',
                    family: 4, 
                    headers: { 'User-Agent': 'NodeJS-SOAP-Client' }
                };

                const reqTrad = https.request(tradOptions, (resTrad) => {
                    let jsonResponse = '';
                    resTrad.on('data', (chunk) => { jsonResponse += chunk; });
                    resTrad.on('end', () => {
                        try {
                            const parsedJson = JSON.parse(jsonResponse);
                            if (parsedJson && parsedJson.responseData && parsedJson.responseData.translatedText) {
                                const resultadoFinal = parsedJson.responseData.translatedText.trim().toLowerCase();
                                res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
                                res.end(resultadoFinal);
                            } else {
                                res.end('Error: Formato JSON no reconocido.');
                            }
                        } catch (e) {
                            res.end('Error: La respuesta del traductor no es un JSON válido.');
                        }
                    });
                });
                reqTrad.end();

            } else {
                res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
                res.end('Error: El servidor SOAP no devolvió el nodo esperado.');
            }
        });
    });

    reqSoap.on('error', (error) => {
        res.writeHead(500, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end(`Error de conexión: ${error.message}`);
    });

    reqSoap.write(envelope);
    reqSoap.end();
});

server.listen(8001, () => {
    console.log('Node Punto 2 activo en http://localhost:8001/clisoap2.js?n=10');
});