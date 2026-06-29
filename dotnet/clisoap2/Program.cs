using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Text.Json;

var builder = WebApplication.CreateBuilder(args);

builder.WebHost.ConfigureKestrel(options =>
{
    options.Listen(IPAddress.Loopback, 8001);
});

var app = builder.Build();

var socketsHandler = new SocketsHttpHandler
{
    ConnectCallback = async (context, cancellationToken) =>
    {
        var entry = await Dns.GetHostEntryAsync(context.DnsEndPoint.Host, AddressFamily.InterNetwork, cancellationToken);
        var socket = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
        await socket.ConnectAsync(entry.AddressList, context.DnsEndPoint.Port, cancellationToken);
        return new NetworkStream(socket, ownsSocket: true);
    }
};
var client = new HttpClient(socketsHandler);
client.DefaultRequestHeaders.Add("User-Agent", "DotNet10-SOAP-Client");

app.MapGet("/clisoap2.cs", async (HttpContext context) =>
{
    string numero = context.Request.Query["n"].ToString();
    if (string.IsNullOrEmpty(numero)) numero = "10";

    string envelope = $"""
    <?xml version="1.0" encoding="utf-8"?>
    <soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
      <soap:Body>
        <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
          <ubiNum>{numero}</ubiNum>
        </NumberToWords>
      </soap:Body>
    </soap:Envelope>
    """;

    string resultadoFinal = "Error al procesar.";

    try
    {
        var content = new StringContent(envelope, Encoding.UTF8, "text/xml");
        var responseSoap = await client.PostAsync("https://www.dataaccess.com/webservicesserver/NumberConversion.wso", content);
        string xmlResponse = await responseSoap.Content.ReadAsStringAsync();

        if (xmlResponse.Contains("<m:NumberToWordsResult>"))
        {
            int inicio = xmlResponse.IndexOf("<m:NumberToWordsResult>") + 23;
            int fin = xmlResponse.IndexOf("</m:NumberToWordsResult>");
            string textoIngles = xmlResponse.Substring(inicio, fin - inicio).Trim();

            string urlTrad = $"https://www.apertium.org/apy/translate?langpair=eng|spa&q={Uri.EscapeDataString(textoIngles)}";
            var responseTrad = await client.GetAsync(urlTrad);
            string jsonResponse = await responseTrad.Content.ReadAsStringAsync();

            using JsonDocument doc = JsonDocument.Parse(jsonResponse);
            if (doc.RootElement.TryGetProperty("responseData", out JsonElement responseData) &&
                responseData.TryGetProperty("translatedText", out JsonElement translatedText))
            {
                resultadoFinal = translatedText.GetString()?.Trim().ToLower() ?? "";
                
               
                resultadoFinal = resultadoFinal.Replace("cincocientos", "quinientos");
                resultadoFinal = resultadoFinal.Replace("sietecientos", "setecientos");
                resultadoFinal = resultadoFinal.Replace("nuevecientos", "novecientos");
            }
            else
            {
                resultadoFinal = "Error: Formato JSON no reconocido.";
            }
        }
        else
        {
            resultadoFinal = "Error: El servidor SOAP no devolvió el nodo esperado.";
        }
    }
    catch (Exception ex)
    {
        resultadoFinal = $"Error de conexión: {ex.Message}";
    }

    context.Response.ContentType = "text/plain; charset=utf-8";
    await context.Response.WriteAsync(resultadoFinal);
});

app.Run();