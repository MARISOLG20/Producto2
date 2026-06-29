const http = require('http');
const https = require('https');
const url = require('url');

const server = http.createServer((req, res) => {
    const parsedUrl = url.parse(req.url, true);
    const pathname = parsedUrl.pathname;

    if (pathname !== '/clisoap1.js') {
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

    const options = {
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

    const reqSoap = https.request(options, (resSoap) => {
        let xmlResponse = '';
        resSoap.on('data', (chunk) => { xmlResponse += chunk; });
        resSoap.on('end', () => {
            let resultadoEn = 'Error: Respuesta inválida.';
            if (xmlResponse.includes('<m:NumberToWordsResult>')) {
                const inicio = xmlResponse.indexOf('<m:NumberToWordsResult>') + 23;
                const fin = xmlResponse.indexOf('</m:NumberToWordsResult>');
                resultadoEn = xmlResponse.substring(inicio, fin).trim();
            }
            res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
            res.end(resultadoEn);
        });
    });

    reqSoap.on('error', (error) => {
        res.writeHead(500, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end(`Error de red: ${error.message}`);
    });

    reqSoap.write(envelope);
    reqSoap.end();
});

server.listen(8000, () => {
    console.log('Node Punto 1 activo en http://localhost:8000/clisoap1.js?n=10');
});