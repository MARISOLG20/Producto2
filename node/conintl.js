const http = require('http');
const url = require('url');


function numeroALetras(n) {
    if (n === 0) return 'cero';

    const unidades = ['', 'uno', 'dos', 'tres', 'cuatro', 'cinco', 'seis', 'siete', 'ocho', 'nueve', 'diez', 
                      'once', 'doce', 'trece', 'catorce', 'quince', 'dieciséis', 'diecisiete', 'dieciocho', 'diecinueve'];
    const decenas = ['', '', 'veinte', 'treinta', 'cuarenta', 'cincuenta', 'sesenta', 'setenta', 'ochenta', 'noventa'];
    const centenas = ['', 'ciento', 'doscientos', 'trescientos', 'cuatrocientos', 'quinientos', 'seiscientos', 'setecientos', 'ochocientos', 'novecientos'];

    if (n < 20) return unidades[n];
    if (n < 30) {
        return n === 20 ? 'veinte' : 'veinti' + unidades[n % 20];
    }
    if (n < 100) {
        const residuo = n % 10;
        return decenas[Math.floor(n / 10)] + (residuo !== 0 ? ' y ' + unidades[residuo] : '');
    }
    if (n === 100) return 'cien';
    if (n < 1000) {
        const residuo = n % 100;
        return centenas[Math.floor(n / 100)] + (residuo !== 0 ? ' ' + numeroALetras(residuo) : '');
    }
    if (n === 1000) return 'mil';
    if (n < 1000000) {
        const miles = Math.floor(n / 1000);
        const residuo = n % 1000;
        const prefijoMil = miles === 1 ? '' : numeroALetras(miles) + ' ';
        return prefijoMil + 'mil' + (residuo !== 0 ? ' ' + numeroALetras(residuo) : '');
    }

    return 'Número fuera de rango';
}

const server = http.createServer((req, res) => {
    const parsedUrl = url.parse(req.url, true);
    const pathname = parsedUrl.pathname;

    if (pathname !== '/conintl.js') {
        res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end('Error 404: Ruta no encontrada');
        return;
    }

    
    const numeroStr = parsedUrl.query.n || '10';
    const numeroInt = parseInt(numeroStr, 10) || 10;

    const resultado = numeroALetras(numeroInt);

    res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
    res.end(resultado);
});

server.listen(8002, () => {
    console.log('Node Punto 3 activo en http://localhost:8002/conintl.js?n=10');
});