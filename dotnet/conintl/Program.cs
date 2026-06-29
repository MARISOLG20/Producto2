using System.Net;

var builder = WebApplication.CreateBuilder(args);

builder.WebHost.ConfigureKestrel(options =>
{
    options.Listen(IPAddress.Loopback, 8002);
});

var app = builder.Build();

string NumeroALetras(int n)
{
    if (n == 0) return "cero";

    string[] unidades = { "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
                          "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve" };
    string[] decenas = { "", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa" };
    string[] centenas = { "", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos" };

    if (n < 20) return unidades[n];
    if (n < 30)
    {
        return n == 20 ? "veinte" : "veinti" + unidades[n % 20];
    }
    if (n < 100)
    {
        int residuo = n % 10;
        return decenas[n / 10] + (residuo != 0 ? " y " + unidades[residuo] : "");
    }
    if (n == 100) return "cien";
    if (n < 1000)
    {
        int residuo = n % 100;
        
        return centenas[n / 100] + (residuo != 0 ? " " + NumeroALetras(residuo) : "");
    }
    if (n == 1000) return "mil";
    if (n < 1000000)
    {
        int miles = n / 1000;
        int residuo = n % 1000;
        string prefijoMil = miles == 1 ? "" : NumeroALetras(miles) + " ";
        return prefijoMil + "mil" + (residuo != 0 ? " " + NumeroALetras(residuo) : "");
    }

    return "Número fuera de rango";
}

app.MapGet("/conintl.cs", async (HttpContext context) =>
{
    string numeroStr = context.Request.Query["n"].ToString();
    if (string.IsNullOrEmpty(numeroStr)) numeroStr = "10";

    if (!int.TryParse(numeroStr, out int numeroInt))
    {
        numeroInt = 10;
    }

    string resultado = NumeroALetras(numeroInt);

    context.Response.ContentType = "text/plain; charset=utf-8";
    await context.Response.WriteAsync(resultado);
});

app.Run();