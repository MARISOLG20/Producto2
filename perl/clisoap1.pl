use strict;
use warnings;
use HTTP::Daemon;
use HTTP::Status;

# Iniciar servidor en el puerto 8000
my $d = HTTP::Daemon->new(LocalAddr => '127.0.0.1', LocalPort => 8000) or die;
print "Perl Punto 1 activo en http://127.0.0.1:8000/clisoap1.pl?n=10\n";

while (my $c = $d->accept) {
    while (my $r = $c->get_request) {
        my $url = $r->uri->path_query;

        # RÚBRICA: Validar que la ruta sea exactamente la solicitada
        if ($url !~ /^\/clisoap1\.pl/) {
            $c->send_error(RC_NOT_FOUND);
            next;
        }

        # Extraer el parámetro dinámico 'n' de la URL
        my $numero = "10";
        if ($url =~ /[?&]n=(\d+)/) {
            $numero = $1;
        }

        # 1. Construcción del Sobre XML SOAP
        my $envelope = <<"XML";
<?xml version="1.0" encoding="utf-8"?>
<soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
  <soap:Body>
    <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
      <ubiNum>$numero</ubiNum>
    </NumberToWords>
  </soap:Body>
</soap:Envelope>
XML

        # Escapar comillas para la ejecución de curl en la terminal
        $envelope =~ s/"/\\"/g;

        # 2. Petición HTTP POST real al servicio web SOAP público
        my $comando = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d \"$envelope\"";
        my $xml_response = `$comando`;

        # 3. Extracción manual del nodo de respuesta mediante expresiones regulares nativas
        my $resultado_en = "Error: Respuesta inválida.";
        if ($xml_response =~ /<m:NumberToWordsResult>(.*?)<\/m:NumberToWordsResult>/s) {
            $resultado_en = $1;
            $resultado_en =~ s/^\s+|\s+$//g; # Limpiar espacios
        }

        # Enviar respuesta al navegador en texto plano y UTF-8
        my $res = HTTP::Response->new(RC_OK);
        $res->header('Content-Type' => 'text/plain; charset=utf-8');
        $res->content($resultado_en);
        $c->send_response($res);
    }
    $c->close;
    undef $c;
}