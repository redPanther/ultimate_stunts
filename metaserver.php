<?php
/*
The list of servers for online games. Needs PHP 7 or newer, and a folder for its files that
the web server must not publish: set USTUNTS_METASERVER_DIR, or use the folder "ustunts-metaserver"
next to the root of the website.
*/
const MAX_AGE = 3600; //seconds since the last update
const MAX_SERVERS = 200, MAX_SERVERS_PER_IP = 5;
const MAX_LOG = 1000000; //bytes

$dir = getenv("USTUNTS_METASERVER_DIR");
if($dir === false || $dir === "") $dir = dirname($_SERVER["DOCUMENT_ROOT"] ?: __DIR__) . "/ustunts-metaserver";
if(!is_dir($dir) && !@mkdir($dir, 0700, true)) fail(500, "The folder for the data doesn't exist");

function fail($code, $text)
{
	http_response_code($code);
	header("Content-Type: text/plain; charset=utf-8");
	exit($text . "\n");
}

//One line of valid text, or "" if it is something else
function getLine($name, $maxLength)
{
	$value = $_POST[$name] ?? "";
	if(!is_string($value) || strlen($value) > $maxLength || !preg_match('/^[^\x00-\x1F\x7F]*$/uD', $value)) return "";
	return trim($value);
}

function html($text)
{
	return htmlspecialchars($text, ENT_NOQUOTES | ENT_SUBSTITUTE, "UTF-8");
}

function addLogEntry($text)
{
	global $dir;
	$file = "$dir/metaserver.log";
	if(is_file($file) && filesize($file) > MAX_LOG) rename($file, "$file.old");
	$text = preg_replace('/[^\x20-\x7E]/', '?', substr($text, 0, 300));
	file_put_contents($file, date("c") . " " . $text . "\n", FILE_APPEND | LOCK_EX);
}

//Every change reads, changes and writes the list while nobody else does
$lock = fopen("$dir/metaserver.lock", "c");
if($lock === false || !flock($lock, LOCK_EX)) fail(500, "The data can't be locked");

$file = "$dir/metaserver.json";
$old = is_file($file) ? json_decode(file_get_contents($file), true) : null;
if(!is_array($old)) $old = array();

$now = time();
$servers = array_values(array_filter($old, function($s) use($now) { return $now - $s["timestamp"] < MAX_AGE; }));

$ip = $_SERVER["REMOTE_ADDR"] ?? "";
$set = isset($_POST["setServer"]);
if($set || isset($_POST["removeServer"]))
{
	$port = filter_var($_POST["port"] ?? "", FILTER_VALIDATE_INT, array("options" => array("min_range" => 1, "max_range" => 65535)));
	if($port === false) fail(400, "Wrong port");

	//The new entry replaces the old one
	$servers = array_values(array_filter($servers, function($s) use($ip, $port) { return $s["ip"] !== $ip || $s["port"] !== $port; }));

	if($set)
	{
		$version = getLine("version", 40);
		$name = getLine("name", 80);
		//The client looks for lines with START and END
		if(!preg_match('/^ULTIMATESTUNTS [0-9.]+$/D', $version) || $name === "") fail(400, "Wrong version or name");
		$own = count(array_filter($servers, function($s) use($ip) { return $s["ip"] === $ip; }));
		if($own >= MAX_SERVERS_PER_IP || count($servers) >= MAX_SERVERS) fail(429, "Too many servers");
		$servers[] = array("version" => $version, "name" => $name, "ip" => $ip, "port" => $port, "timestamp" => $now);
	}
	addLogEntry(($set ? "setServer" : "removeServer") . " $ip:$port" . ($set ? " $name" : ""));
}

if($servers !== $old)
{
	//Never leave half a file
	$temporary = "$file.new";
	if(file_put_contents($temporary, json_encode($servers)) === false || !rename($temporary, $file)) fail(500, "The data can't be saved");
}
flock($lock, LOCK_UN);

header("Content-Type: text/html; charset=utf-8");
header("Content-Security-Policy: default-src 'none'");
header("X-Content-Type-Options: nosniff");
ob_start();
?>
<!DOCTYPE html>
<html lang="en">
<head><meta charset="utf-8"><title>Ultimate Stunts metaserver</title></head>
<body>
<h1>Ultimate Stunts metaserver interface</h1>
<p>The purpose of this page is to connect Ultimate Stunts players
over the internet with each other. This works as follows:</p>
<ul>
	<li>Server programs post their data on this page</li>
	<li>Client programs read the server list from this page</li>
</ul>
<p>Client programs can not really read HTML: instead, they ignore everything
until a single line with the text "START" is found. Then, they read and
parse the server list, until a line containing "END" is found.</p>
<p>The following section, containing the server list, is used by the client
program:</p>
<pre>
START
<?php
foreach($servers as $s)
	echo html($s["version"]) . "\n" . html($s["name"]) . "\n" . html($s["ip"]) . "\n" . $s["port"] . "\n" . $s["timestamp"] . "\n\n";
?>
END
</pre>
<p>For each server, the lines are: the version of the network protocol, the name of the server,
its IP number, its UDP port, and the time of the last contact. An empty line is the end.</p>
</body>
</html>
<?php
header("Content-Length: " . ob_get_length());
ob_end_flush();
