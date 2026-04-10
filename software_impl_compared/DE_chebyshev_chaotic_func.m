
function [gbest,gbestval]= DE_chebyshev_chaotic_func(fhd,Dimension,Particle_Number,Max_Gen,VRmin,VRmax,varargin)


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

% Problem Definition
% Simple Bound of Search dimension
nd=Dimension;
if size(VRmin,2)==1
    lb=VRmin*ones(1,nd);
    ub=VRmax*ones(1,nd);
else
    lb=VRmin;
    ub=VRmax;
end

% CostFunction=@(x) Sphere(x);    % Cost Function

nVar=Dimension;            % Number of Decision Variables

VarSize=[1 nVar];   % Decision Variables Matrix Size

VarMin=lb;          % Lower Bound of Decision Variables
VarMax=ub;          % Upper Bound of Decision Variables

%% DE Parameters

% MaxIt=1000;      % Maximum Number of Iterations

nPop=Particle_Number;        % Population Size

beta_min=0.2;   % Lower Bound of Scaling Factor
beta_max=0.8;   % Upper Bound of Scaling Factor

pCR=0.2;        % Crossover Probability

%% Initialization

empty_individual.Position=[];
empty_individual.Cost=[];

BestSol.Cost=inf;
fitcount = 0;
pop=repmat(empty_individual,nPop,1);

for i=1:nPop
    
    pop(i).Position=unifrnd(VarMin,VarMax,VarSize);
    [pop(i).Cost,IND] = min(feval(fhd,pop(i).Position',varargin{:}));
    
    if pop(i).Cost<BestSol.Cost
        BestSol=pop(i);
    end
    
end
fitcount = fitcount + nPop;
BestCost=zeros(Max_Gen,1);

% Initialization for chaotic sequence using Chebyshev map
    Initial_Value = rand(1, Particle_Number);  % Initial values for the chaotic sequence
    Max_iter = Max_Gen;  % Same as the number of iterations
    Index = 1;  % 1 for Chebyshev map
    chaotic_seq = chaos_for_vectors(Index, Initial_Value, Max_iter);
    
    
%% DE Main Loop
count=1;
value_DE_chebyshev_chaotic(count)=BestSol.Cost;
for it=2:Max_Gen
    count=count+1;
    % Select the chaotic 'a' for this iteration
    chaotic_a = chaotic_seq(it);
    
    for i=1:nPop
        
       x = pop(i).Position;

            % Select 'a' from chaotic sequence instead of random selection
            [~, a] = min(abs(chaotic_a - [pop(:).Cost]));

            % Randomly select 'b' and 'c'
            A = randperm(nPop);
            A(A == i | A == a) = [];
            b = A(1);
            c = A(2);
        
        % Mutation
        beta=unifrnd(beta_min,beta_max,VarSize);
        y=pop(a).Position+beta.*(pop(b).Position-pop(c).Position);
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
        [NewSol.Cost,IND] = min(feval(fhd,NewSol.Position',varargin{:}));
        
        if NewSol.Cost<pop(i).Cost
            pop(i)=NewSol;
            
            if pop(i).Cost<BestSol.Cost
               BestSol=pop(i);
            end
        end
        
    end
    fitcount = fitcount + nPop;
    % Update Best Cost
%     BestCost(it)=BestSol.Cost;
    
    % Show Iteration Information
%     disp(['Iteration ' num2str(it) ': Best Cost = ' num2str(BestCost(it))]);
    
    value_DE_chebyshev_chaotic(count)=BestSol.Cost;
    gbestval = BestSol.Cost;
    gbest = BestSol;
end
disp(strcat('cfo_value_DE_chebyshev_chaotic : Total number of iterations=',num2str(count)));

%%  Commented out the line below to use one compatible with my main_mpsoc.m. 
%%  When running main.m, the change can be reversed, uncomment it 
%%  and comment the one below it.

%   save('DE_chebyshev_chaotic.mat','value_DE_chebyshev_chaotic');

save('DE_chebyshev_chaotic.mat', ...
    'value_DE_chebyshev_chaotic', ...
    'chaotic_seq');



% %% Show Results
% 
% figure;
% %plot(BestCost);
% semilogy(BestCost, 'LineWidth', 2);
% xlabel('Iteration');
% ylabel('Best Cost');
% grid on;

end