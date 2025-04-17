class Node {
    visit(visitor)
    {
        return visitor["visit" + this.constructor.name];
    }
}

class SubNode extends Node {}

let o = { visitSubNode: 42 };
%PrepareFunctionForOptimization(Node.prototype.visit);
console.log(new SubNode().visit(o));
console.log(new SubNode().visit(o));
%OptimizeMaglevOnNextCall(Node.prototype.visit);
console.log(new SubNode().visit(o));
%OptimizeFunctionOnNextCall(Node.prototype.visit);
console.log(new SubNode().visit(o));
