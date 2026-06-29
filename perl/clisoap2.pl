use strict;
use warnings;
use HTTP::Daemon;
use HTTP::Status;

my $d = HTTP::Daemon->new(LocalAddr => '127.0.0.1', LocalPort => 8001) or die;
print "Perl Punto 2 activo en http://127.0.0.1:8001/clisoap2.pl?n=10\n";

while (my $c = $d->accept) {
    while (my $r = $c->get_request) {
        my $url = $r->uri->path_query;

        if ($url !~ /^\/clisoap2\.pl/) {
            $c->send_error(RC_NOT_FOUND);
            next;
        }

        my $numero = "10";
        if ($url =~ /[?&]n=(\d+)/) {
            $numero = $1;
        }

        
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

        $envelope =~ s/"/\\"/g;
        my $comando_soap = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d \"$envelope\"";
        my $xml_response = `$comando_soap`;

        my $resultado_final = "Error al procesar.";

        if ($xml_response =~ /<m:NumberToWordsResult>(.*?)<\/m:NumberToWordsResult>/s) {
            my $texto_ingles = $1;
            $texto_ingles =~ s/^\s+|\s+$//g;

            my $texto_url = $texto_ingles;
            $texto_url =~ s/ /%20/g;

            my $comando_trad = "curl -s \"https://www.apertium.org/apy/translate?langpair=eng|spa&q=$texto_url\"";
            my $json_response = `$comando_trad`;

     
            if ($json_response =~ /"translatedText"\s*:\s*"(.*?)"/) {
                $resultado_final = lc($1); 
            } else {
                $resultado_final = "Error: El servicio de traducción cambió el formato del JSON.";
            }
        } else {
            $resultado_final = "Error: El servidor SOAP no respondió correctamente.";
        }

        my $res = HTTP::Response->new(RC_OK);
        $res->header('Content-Type' => 'text/plain; charset=utf-8');
        $res->content($resultado_final);
        $c->send_response($res);
    }
    $c->close;
    undef $c;
}