using System.Net;
using System.Net.Sockets;
using System.Text;

var builder = WebApplication.CreateBuilder(args);

builder.WebHost.ConfigureKestrel(options =>
{
    options.Listen(IPAddress.Loopback, 8000);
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

app.MapGet("/clisoap1.cs", async (HttpContext context) =>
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

    try
    {
        var content = new StringContent(envelope, Encoding.UTF8, "text/xml");
        var response = await client.PostAsync("https://www.dataaccess.com/webservicesserver/NumberConversion.wso", content);
        string xmlResponse = await response.Content.ReadAsStringAsync();

        string resultadoEn = "Error: Respuesta inválida.";
        if (xmlResponse.Contains("<m:NumberToWordsResult>"))
        {
            int inicio = xmlResponse.IndexOf("<m:NumberToWordsResult>") + 23;
            int fin = xmlResponse.IndexOf("</m:NumberToWordsResult>");
            resultadoEn = xmlResponse.Substring(inicio, fin - inicio).Trim();
        }

        context.Response.ContentType = "text/plain; charset=utf-8";
        await context.Response.WriteAsync(resultadoEn);
    }
    catch (Exception ex)
    {
        context.Response.ContentType = "text/plain; charset=utf-8";
        await context.Response.WriteAsync($"Error de red: {ex.Message}");
    }
});

app.Run();