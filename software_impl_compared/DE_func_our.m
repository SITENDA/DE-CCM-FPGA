%
% Copyright (c) 2015, Yarpiz (www.yarpiz.com)
% All rights reserved. Please read the "license.txt" for license terms.
%
% Project Code: YPEA107
% Project Title: Implementation of Differential Evolution (DE) in MATLAB
% Publisher: Yarpiz (www.yarpiz.com)
% 
% Developer: S. Mostapha Kalami Heris (Member of Yarpiz Team)
% 
% Contact Info: sm.kalami@gmail.com, info@yarpiz.com
%
% 
% clc;
% clear;
% close all;

%% Problem Definition
function [gbest_DE,gbestval_DE,BestCost]= DE_func_our(fhd,Dimension,Particle_Number,Max_Gen,VRmin,VRmax,varargin)
% CostFunction=@(x) Sphere(x);    % Cost Function

nVar=Dimension;            % Number of Decision Variables

VarSize=[1 nVar];   % Decision Variables Matrix Size

VarMin=VRmin;          % Lower Bound of Decision Variables
VarMax= VRmax;          % Upper Bound of Decision Variables

%% DE Parameters

MaxIt=Max_Gen;      % Maximum Number of Iterations

nPop=Particle_Number;        % Population Size

beta_min=0.2;   % Lower Bound of Scaling Factor
beta_max=0.8;   % Upper Bound of Scaling Factor

pCR=0.2;        % Crossover Probability

%% Initialization

empty_individual.Position=[];
empty_individual.Cost=[];

BestSol.Cost=inf;

pop=repmat(empty_individual,nPop,1);

for i=1:nPop

    pop(i).Position=unifrnd(VarMin,VarMax,VarSize);
    
%     pop(i).Cost=CostFunction(pop(i).Position);
    pop(i).Cost= feval(fhd,pop(i).Position',varargin{:});
    
    if pop(i).Cost<BestSol.Cost
        BestSol=pop(i);
    end
    
end

BestCost=zeros(MaxIt,1);
BestCost(1) = BestSol.Cost;
%% DE Main Loop

for it=2:MaxIt
    
    for i=1:nPop
        
        x=pop(i).Position;
        
        A=randperm(nPop);
        
        A(A==i)=[];
        
        a=A(1);
        b=A(2);
        c=A(3);
        
        % Mutation
        %beta=unifrnd(beta_min,beta_max);
        beta=unifrnd(beta_min,beta_max,VarSize);
        y=pop(a).Position+beta.*(pop(b).Position-pop(c).Position);
        y=y+normrnd(0,10,VarSize);
        y = max(y, VarMin);
		y = min(y, VarMax);
		
        % Crossover
        z=zeros(size(x));
        j0=randi([1 numel(x)]);
        for j=1:numel(x)
            if j==j0 || rand<=pCR
                z(j)=y(j);
            else
                z(j)=x(j);
            end
        end
        
        NewSol.Position=z;
%         NewSol.Cost=CostFunction(NewSol.Position);
        NewSol.Cost=feval(fhd,NewSol.Position',varargin{:});
        if NewSol.Cost<pop(i).Cost
            pop(i)=NewSol;
            
            if pop(i).Cost<BestSol.Cost
               BestSol=pop(i);
            end
        end
        
    end
    
    % Update Best Cost
    BestCost(it)=BestSol.Cost;
    gbest_DE = BestSol.Position;
    gbestval_DE = BestSol.Cost;
    value_DE_func_our(it)=BestCost(it);
    % Show Iteration Information
%     disp(['Iteration ' num2str(it) ': Best Cost = ' num2str(BestCost(it))]);
    
end

%% Show Results
% 
% figure;
% plot(BestCost);
% semilogy(BestCost, 'LineWidth', 2);
% xlabel('Iteration');
% ylabel('Best Cost');
% grid on;

disp(strcat('cfo_value_GSA : Total number of iterations=',num2str(count)));
save('DE_func_our.mat','value_DE_func_our');

end