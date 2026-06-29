use strict;
use warnings;
use HTTP::Daemon;
use HTTP::Status;

sub numero_a_letras {
    my ($n) = @_;
    return "cero" if $n == 0;

    my @unidades = ("", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
                    "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve");
    my @decenas  = ("", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa");
    my @centenas = ("", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos");

    return $unidades[$n] if $n < 20;
    
    if ($n < 30) {
        return "veinte" if $n == 20;
        return "veinti" . $unidades[$n % 20];
    }
    if ($n < 100) {
        my $residuo = $n % 10;
        return $decenas[int($n / 10)] . ($residuo != 0 ? " y " . $unidades[$residuo] : "");
    }
    return "cien" if $n == 100;
    if ($n < 1000) {
        my $residuo = $n % 100;
        return $centenas[int($n / 100)] . ($residuo != 0 ? " " . numero_a_letras($residuo) : "");
    }
    return "mil" if $n == 1000;
    if ($n < 1000000) {
        my $miles = int($n / 1000);
        my $residuo = $n % 1000;
        my $prefijo_mil = ($miles == 1) ? "" : numero_a_letras($miles) . " ";
        return $prefijo_mil . "mil" . ($residuo != 0 ? " " . numero_a_letras($residuo) : "");
    }
    return "Número fuera de rango";
}

my $d = HTTP::Daemon->new(LocalAddr => '127.0.0.1', LocalPort => 8002) or die;
print "Perl Punto 3 activo en http://127.0.0.1:8002/conintl.pl?n=10\n";

while (my $c = $d->accept) {
    while (my $r = $c->get_request) {
        my $url = $r->uri->path_query;

        if ($url !~ /^\/conintl\.pl/) {
            $c->send_error(RC_NOT_FOUND);
            next;
        }

        my $numero = 10;
        if ($url =~ /[?&]n=(\d+)/) {
            $numero = int($1);
        }

        my $resultado = numero_a_letras($numero);

        my $res = HTTP::Response->new(RC_OK);
        $res->header('Content-Type' => 'text/plain; charset=utf-8');
        $res->content($resultado);
        $c->send_response($res);
    }
    $c->close;
    undef $c;
}