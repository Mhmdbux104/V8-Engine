// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import * as path from 'path';
import { window, workspace, ExtensionContext, WorkspaceConfiguration, OutputChannel, StatusBarAlignment } from 'vscode';
import { ErrorHandler, Message, ErrorAction, CloseAction, Trace, RevealOutputChannelOn, State } from 'vscode-languageclient';

import {
    LanguageClient,
    LanguageClientOptions,
    ServerOptions,
    TransportKind
} from 'vscode-languageclient';

let client: LanguageClient;
let outputChannel: OutputChannel;

class TorqueErrorHandler implements ErrorHandler {
    constructor(readonly config: WorkspaceConfiguration) {}

    error(error: Error, message: Message, count: number): ErrorAction {
        outputChannel.appendLine("TorqueErrorHandler: ");
        outputChannel.append(error.toString());
        outputChannel.append(message.toString());
        return ErrorAction.Continue;
    }

    closed(): CloseAction {
        return CloseAction.DoNotRestart;
    }
}

export function activate(context: ExtensionContext) {
    // Create a status bar item that displays the current status of the language server.
    const statusBarItem = window.createStatusBarItem(StatusBarAlignment.Left, 0);
    statusBarItem.text = "torque-ls: <unknown>";
    statusBarItem.show();

    const torqueConfiguration = workspace.getConfiguration("torque.ls");
    let serverExecutable: string | null = torqueConfiguration.get("executable");
    if (serverExecutable == null) {
        serverExecutable = path.join(workspace.rootPath, "out", "x64.release", "torque-language-server");
    }

    let serverArguments = [];
    const loggingEnabled: boolean = torqueConfiguration.get("logging");
    if (loggingEnabled) {
        const logfile = torqueConfiguration.get("logfile");
        serverArguments = ["-l", logfile];
    }

    const serverOptions: ServerOptions = { command: serverExecutable, args: serverArguments };

    outputChannel = window.createOutputChannel("Torque Language Server");

    const clientOptions: LanguageClientOptions = {
        documentSelector: [{ scheme: 'file', language: 'torque' }],
        diagnosticCollectionName: 'torque',
        outputChannel: outputChannel,
        revealOutputChannelOn: RevealOutputChannelOn.Info,
        initializationFailedHandler: (e) => {
          console.log(e);
          return false;
        },
        errorHandler: new TorqueErrorHandler(workspace.getConfiguration('torque'))
    };

    // Create the language client and start the client.
    client = new LanguageClient('torque', 'Torque Language Server', serverOptions, clientOptions);
    client.trace = Trace.Verbose;

    // Update the status bar according to the client state.
    client.onDidChangeState((event) => {
        if (event.newState == State.Running) {
            statusBarItem.text = "torque-ls: Running";
        } else if (event.newState == State.Starting) {
            statusBarItem.text = "torque-ls: Starting";
        } else {
            statusBarItem.text = "torque-ls: Stopped";
        }
    });

    // This will start client and server.
    client.start();

    client.onReady().then(() => {
        // The server needs an initial list of all the Torque files
        // in the workspace, send them over.
        workspace.findFiles("**/*.tq").then((uris) => {
            client.sendNotification("torque/fileList",
                { files: uris.map(uri => uri.toString())});
        });
    });
}

export function deactivate(): Thenable<void> | undefined {
    if (!client) return undefined;
    return client.stop();
}
