import * as path from 'path';
import { platform } from 'os';

import * as vscode from 'vscode';

import {
	LanguageClient,
	LanguageClientOptions,
	ServerOptions,
	TransportKind,
	Trace,
	State
} from 'vscode-languageclient/node';

let client: LanguageClient | undefined;
// Shared by all clients: a client that fails to start never releases its own channel
let outputChannel: vscode.OutputChannel | undefined;

type ServerTraceLevel = 'off' | 'messages' | 'verbose';

const traceLevels: Record<ServerTraceLevel, Trace> = {
	off: Trace.Off,
	messages: Trace.Messages,
	verbose: Trace.Verbose
};

function getServerTrace(): Trace {
	const traceLevel = vscode.workspace.getConfiguration('mint').get<ServerTraceLevel>('trace.server', 'off');
	return traceLevels[traceLevel];
}

function createLanguageClient(): LanguageClient {
	const settings = vscode.workspace.getConfiguration('mint');
	const serverCommand = settings.get<string>('server.path', 'mint');

	// The server is a Mint script launched by the Mint interpreter.
	const serverOptions: ServerOptions = {
		run: {
			command: serverCommand,
			transport: TransportKind.stdio,
			args: ['minter', '--check-parent-process', '-vv']
		},
		debug: {
			command: serverCommand,
			transport: TransportKind.stdio,
			args: ['minter', '--check-parent-process', '-vv']
		}
	};

	const clientOptions: LanguageClientOptions = {
		documentSelector: [{ scheme: 'file', language: 'mint' }],
		outputChannel: outputChannel ??= vscode.window.createOutputChannel('Minter'),
		synchronize: {
			fileEvents: vscode.workspace.createFileSystemWatcher('**/.clientrc')
		}
	};

	const languageClient = new LanguageClient(
		'MinterLanguageServer',
		'Minter',
		serverOptions,
		clientOptions
	);

	languageClient.setTrace(getServerTrace());
	languageClient.onDidChangeState((state) => {
		console.log(`Minter client state changed: ${state.newState}`);
		if (state.newState === State.Running) {
			console.log('Minter language server is ready');
		}
	});

	languageClient.onNotification('window/logMessage', (params) => {
		console.log('Server log:', params.message);
	});

	languageClient.onNotification('window/showMessage', (params) => {
		console.log('Server message:', params.message);
	});

	return languageClient;
}

async function startLanguageClient(): Promise<void> {
	const languageClient = createLanguageClient();
	client = languageClient;

	try {
		await languageClient.start();
	} catch (error) {
		console.error('Failed to start Minter client:', error);
		const message = error instanceof Error ? error.message : String(error);
		vscode.window.showErrorMessage(`Failed to start Minter client: ${message}`);
	}
}

class MintConfigurationProvider implements vscode.DebugConfigurationProvider {

	resolveDebugConfiguration(folder: vscode.WorkspaceFolder | undefined, config: vscode.DebugConfiguration, token?: vscode.CancellationToken): vscode.ProviderResult<vscode.DebugConfiguration> {
		if (!config.type && !config.request && !config.name) {
			const editor = vscode.window.activeTextEditor;
			if (editor && editor.document.languageId === 'mint') {
				config.type = 'mint';
				config.name = 'Launch ${file}';
				config.request = 'launch';
				config.program = '${file}';
				config.stopOnEntry = true;
			}
		}

		if (!config.program) {
			return vscode.window.showInformationMessage("Cannot find a program to debug").then(_ => {
				return undefined;	// abort launch
			});
		}

		return config;
	}
}

class MdbgAdapterFactory implements vscode.DebugAdapterDescriptorFactory {
	createDebugAdapterDescriptor(_session: vscode.DebugSession): vscode.ProviderResult<vscode.DebugAdapterDescriptor> {

		// The debugger is implemented by mdbg
		const debuggerDir = path.normalize(platform() === 'win32' ? 'C:/mint/bin' : '/bin');
		const debuggerCommand = path.join(debuggerDir, platform() === 'win32' ? 'mdbg.exe' : 'mdbg');

		// Options
		const debuggerOptions = {
			cwd: debuggerDir
		};

		return new vscode.DebugAdapterExecutable(debuggerCommand, ["--stdio"], debuggerOptions);
	}
}

class MdbgAdapterTrackerFactory implements vscode.DebugAdapterTrackerFactory {
	static mdbgChannel = vscode.window.createOutputChannel("Mdbg");
	createDebugAdapterTracker(_session: vscode.DebugSession): vscode.ProviderResult<vscode.DebugAdapterTracker> {
		return {
			onWillReceiveMessage: (m: any) => MdbgAdapterTrackerFactory.mdbgChannel.appendLine(`[info] To server: ${JSON.stringify(m)}`),
			onDidSendMessage: (m: any) => MdbgAdapterTrackerFactory.mdbgChannel.appendLine(`[info] From server: ${JSON.stringify(m)}`),
			onError: (e: Error) => MdbgAdapterTrackerFactory.mdbgChannel.appendLine(`[error] ${e.name}: ${e.message}`)
		};
	}
}

export function activate(context: vscode.ExtensionContext) {

	context.subscriptions.push(
		vscode.commands.registerCommand('extension.mint.runEditorContents', (resource: vscode.Uri) => {
			let targetResource = resource;
			if (!targetResource && vscode.window.activeTextEditor) {
				targetResource = vscode.window.activeTextEditor.document.uri;
			}
			if (targetResource) {
				vscode.debug.startDebugging(undefined, {
					type: 'mint',
					name: 'Run File',
					request: 'launch',
					program: targetResource.fsPath
				},
					{ noDebug: true }
				);
			}
		}),
		vscode.commands.registerCommand('extension.mint.debugEditorContents', (resource: vscode.Uri) => {
			let targetResource = resource;
			if (!targetResource && vscode.window.activeTextEditor) {
				targetResource = vscode.window.activeTextEditor.document.uri;
			}
			if (targetResource) {
				vscode.debug.startDebugging(undefined, {
					type: 'mint',
					name: 'Debug File',
					request: 'launch',
					program: targetResource.fsPath,
					stopOnEntry: true
				});
			}
		}));

	context.subscriptions.push(vscode.commands.registerCommand('extension.mint.getProgramName', config => {
		return vscode.window.showInputBox({
			placeHolder: 'Please enter the name of a mint script in the workspace folder',
			value: 'script.mn'
		});
	}));

	const provider = new MintConfigurationProvider();
	context.subscriptions.push(vscode.debug.registerDebugConfigurationProvider('mint', provider));

	const factory = new MdbgAdapterFactory();
	context.subscriptions.push(vscode.debug.registerDebugAdapterDescriptorFactory('mint', factory));

	const tracker = new MdbgAdapterTrackerFactory();
	context.subscriptions.push(vscode.debug.registerDebugAdapterTrackerFactory('mint', tracker));

	void startLanguageClient();

	// Restarts are queued so that two of them never run at the same time
	let restartQueue = Promise.resolve();
	const restartLanguageClient = (): Promise<void> => {
		restartQueue = restartQueue.then(async () => {
			const previousClient = client;
			client = undefined;
			try {
				// The server only answers the shutdown request once its current task is
				// done, indexing the workspace can take longer than the default 2 s
				await previousClient?.dispose(30000);
			} catch (error) {
				// A server that failed to start or does not answer must not prevent the restart
				console.error('Failed to stop Minter client:', error);
			}
			await startLanguageClient();
		}).catch(error => {
			console.error('Failed to restart Minter client:', error);
			const message = error instanceof Error ? error.message : String(error);
			vscode.window.showErrorMessage(`Failed to restart Minter client: ${message}`);
		});
		return restartQueue;
	};

	context.subscriptions.push(
		vscode.commands.registerCommand('extension.mint.restartServer', restartLanguageClient),
		vscode.workspace.onDidChangeConfiguration(event => {
			if (event.affectsConfiguration('mint.server.path')) {
				void restartLanguageClient();
			} else if (event.affectsConfiguration('mint.trace.server')) {
				client?.setTrace(getServerTrace());
			}
		})
	);
}

export function deactivate(): Thenable<void> | undefined {
	if (client) {
		return client.stop();
	}
	return undefined;
}
